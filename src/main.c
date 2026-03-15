#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <cglm/cglm.h>

#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

void save_window_settings(GLFWwindow *window)
{
    FILE *file = fopen("settings.txt", "w");
    if (file)
    {
        int x, y, width, height;
        glfwGetWindowPos(window, &x, &y);
        glfwGetWindowSize(window, &width, &height);
        fprintf(file, "Window X: %d\n", x);
        fprintf(file, "Window Y: %d\n", y);
        fprintf(file, "Window Width: %d\n", width);
        fprintf(file, "Window Height: %d\n", height);
        fclose(file);
    }
    else
    {
        fprintf(stderr, "Failed to open settings.txt for writing\n");
    }
}

bool load_window_settings(GLFWwindow *window)
{
    FILE *file = fopen("settings.txt", "r");
    if (file)
    {
        int x, y, width, height;
        if (fscanf(file, "Window X: %d\n", &x) == 1 &&
            fscanf(file, "Window Y: %d\n", &y) == 1 &&
            fscanf(file, "Window Width: %d\n", &width) == 1 &&
            fscanf(file, "Window Height: %d\n", &height) == 1)
        {
            glfwSetWindowPos(window, x, y);
            glfwSetWindowSize(window, width, height);
            fclose(file);
            return true;
        }
        else
        {
            fprintf(stderr, "Failed to parse settings.txt\n");
            fclose(file);
            return false;
        }
    }
    else
    {
        fprintf(stderr, "Failed to open settings.txt for reading\n");
    }
    return false;
}

char *read_file_into_string(const char *filename)
{
    FILE *f = fopen(filename, "rb");
    if (f == NULL)
    {
        fprintf(stderr, "Error opening file %s ", filename);
        perror("");
        return NULL;
    }

    // Determine the file size
    fseek(f, 0, SEEK_END);
    long length = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (length == -1)
    {
        perror("Error getting file size");
        fclose(f);
        return NULL;
    }

    // Allocate memory for the string (+1 for the null terminator)
    char *buffer = (char *)malloc(length + 1);
    if (buffer == NULL)
    {
        perror("Error allocating memory");
        fclose(f);
        return NULL;
    }

    // Read the file content into the buffer
    size_t bytes_read = fread(buffer, 1, length, f);
    fclose(f);

    if (bytes_read != length)
    {
        perror("Error reading file content");
        free(buffer);
        return NULL;
    }

    // Add the null terminator at the end to make it a valid C string
    buffer[length] = '\0';

    return buffer;
}

static void error_callback(int error, const char *description)
{
    fprintf(stderr, "Error: %s\n", description);
}

typedef struct
{
    unsigned int width;
    unsigned int height;
    unsigned char *data; // RGB only
} Image;

Image *load_bmp(const char *filename)
{
    FILE *f = fopen(filename, "rb");
    if (!f)
        return NULL;

    uint16_t bfType = 0;
    if (fread(&bfType, sizeof(bfType), 1, f) != 1 || bfType != 0x4D42)
    {
        fclose(f);
        return NULL;
    }

    if (fseek(f, 10, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }

    uint32_t pixel_data_offset = 0;
    if (fread(&pixel_data_offset, sizeof(pixel_data_offset), 1, f) != 1)
    {
        fclose(f);
        return NULL;
    }

    if (fseek(f, 18, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }

    int32_t width = 0;
    int32_t height = 0;
    if (fread(&width, sizeof(width), 1, f) != 1 ||
        fread(&height, sizeof(height), 1, f) != 1 ||
        width <= 0 || height == 0)
    {
        fclose(f);
        return NULL;
    }

    if (fseek(f, 28, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }

    uint16_t bpp = 0;
    uint32_t compression = 0;
    if (fread(&bpp, sizeof(bpp), 1, f) != 1 ||
        fread(&compression, sizeof(compression), 1, f) != 1 ||
        bpp != 24 || compression != 0)
    {
        fclose(f);
        return NULL;
    }

    const bool is_top_down = height < 0;
    const int32_t image_height = is_top_down ? -height : height;
    const size_t row_padded = (((size_t)width * 3u) + 3u) & ~3u;
    unsigned char *data = malloc((size_t)width * (size_t)image_height * 3u);
    unsigned char *row = malloc(row_padded);
    if (!data || !row)
    {
        free(data);
        free(row);
        fclose(f);
        return NULL;
    }

    if (fseek(f, (long)pixel_data_offset, SEEK_SET) != 0)
    {
        free(data);
        free(row);
        fclose(f);
        return NULL;
    }

    for (int32_t y = 0; y < image_height; y++)
    {
        if (fread(row, 1, row_padded, f) != row_padded)
        {
            free(data);
            free(row);
            fclose(f);
            return NULL;
        }

        const int32_t dst_y = is_top_down ? (image_height - 1 - y) : y;
        for (int32_t x = 0; x < width; x++)
        {
            size_t dst = ((size_t)dst_y * (size_t)width + (size_t)x) * 3u;
            data[dst + 0] = row[(size_t)x * 3u + 2u]; // R
            data[dst + 1] = row[(size_t)x * 3u + 1u]; // G
            data[dst + 2] = row[(size_t)x * 3u + 0u]; // B
        }
    }

    free(row);
    fclose(f);

    Image *img = malloc(sizeof(Image));
    if (!img)
    {
        free(data);
        return NULL;
    }

    img->width = (unsigned int)width;
    img->height = (unsigned int)image_height;
    img->data = data;
    return img;
}

void free_image(Image *img)
{
    if (img)
    {
        free(img->data);
        free(img);
    }
}

typedef struct Vertex
{
    vec3 position;
    vec3 normal;
    vec2 texcoord;
} Vertex;

typedef struct Mesh
{
    Vertex *vertices;
    unsigned int *indices;
    size_t vertex_count;
    size_t index_count;
} Mesh;

// Helper: count number of v, vt, vn, f lines for preallocation
static void obj_count_lines(const char *path, size_t *v_count, size_t *vt_count, size_t *vn_count, size_t *f_count)
{
    *v_count = *vt_count = *vn_count = *f_count = 0;
    FILE *file = fopen(path, "r");
    if (!file)
        return;
    char line[256];
    while (fgets(line, sizeof(line), file))
    {
        if (strncmp(line, "v ", 2) == 0)
            (*v_count)++;
        else if (strncmp(line, "vn ", 3) == 0)
            (*vn_count)++;
        else if (strncmp(line, "vt ", 3) == 0)
            (*vt_count)++;
        else if (strncmp(line, "f ", 2) == 0)
            (*f_count)++;
    }
    fclose(file);
}

static bool parse_obj_face_triplet(const char *token, int *v_idx, int *vt_idx, int *vn_idx)
{
    return sscanf(token, "%d/%d/%d", v_idx, vt_idx, vn_idx) == 3;
}

static bool ensure_mesh_capacity(Mesh *mesh, size_t *capacity, size_t required)
{
    if (required <= *capacity)
        return true;

    size_t new_capacity = *capacity;
    while (required > new_capacity)
        new_capacity *= 2;

    Vertex *new_vertices = realloc(mesh->vertices, new_capacity * sizeof(Vertex));
    if (!new_vertices)
        return false;
    mesh->vertices = new_vertices;

    unsigned int *new_indices = realloc(mesh->indices, new_capacity * sizeof(unsigned int));
    if (!new_indices)
        return false;
    mesh->indices = new_indices;

    *capacity = new_capacity;
    return true;
}

Mesh *load_obj(const char *path)
{
    size_t v_count, vt_count, vn_count, f_count;
    obj_count_lines(path, &v_count, &vt_count, &vn_count, &f_count);

    if (v_count == 0 || f_count == 0)
        return NULL; // nothing to load

    vec3 *temp_vertices = malloc(v_count * sizeof(vec3));
    vec3 *temp_normals = malloc(vn_count * sizeof(vec3));
    vec2 *temp_texcoords = malloc(vt_count * sizeof(vec2));

    Mesh *mesh = malloc(sizeof(Mesh));
    if (!mesh)
    {
        free(temp_vertices);
        free(temp_normals);
        free(temp_texcoords);
        return NULL;
    }

    // Faces may be quads/ngons, so allocate a conservative initial capacity.
    size_t capacity = f_count * 6;
    if (capacity == 0)
        capacity = 3;

    mesh->vertex_count = 0;
    mesh->index_count = 0;
    mesh->vertices = malloc(capacity * sizeof(Vertex));
    mesh->indices = malloc(capacity * sizeof(unsigned int));
    if (!mesh->vertices || !mesh->indices)
    {
        free(temp_vertices);
        free(temp_normals);
        free(temp_texcoords);
        free(mesh->vertices);
        free(mesh->indices);
        free(mesh);
        return NULL;
    }

    FILE *file = fopen(path, "r");
    if (!file)
    {
        free(temp_vertices);
        free(temp_normals);
        free(temp_texcoords);
        free(mesh->vertices);
        free(mesh->indices);
        free(mesh);
        return NULL;
    }

    // Fill temp arrays
    size_t vi = 0, vti = 0, vni = 0;
    char line[256];
    while (fgets(line, sizeof(line), file))
    {
        if (strncmp(line, "v ", 2) == 0)
        {
            sscanf(line + 2, "%f %f %f",
                   &temp_vertices[vi][0],
                   &temp_vertices[vi][1],
                   &temp_vertices[vi][2]);
            vi++;
        }
        else if (strncmp(line, "vn ", 3) == 0)
        {
            sscanf(line + 3, "%f %f %f",
                   &temp_normals[vni][0],
                   &temp_normals[vni][1],
                   &temp_normals[vni][2]);
            vni++;
        }
        else if (strncmp(line, "vt ", 3) == 0)
        {
            sscanf(line + 3, "%f %f",
                   &temp_texcoords[vti][0],
                   &temp_texcoords[vti][1]);
            vti++;
        }
    }
    fclose(file);

    // Second pass: read faces
    file = fopen(path, "r");
    if (!file)
    {
        free(temp_vertices);
        free(temp_normals);
        free(temp_texcoords);
        free(mesh->vertices);
        free(mesh->indices);
        free(mesh);
        return NULL;
    }

    size_t vertex_idx = 0;
    while (fgets(line, sizeof(line), file))
    {
        if (strncmp(line, "f ", 2) == 0)
        {
            int vi_[32], ti_[32], ni_[32];
            size_t face_vertex_count = 0;

            char *saveptr = NULL;
            char *token = strtok_r(line + 2, " \t\r\n", &saveptr);
            while (token && face_vertex_count < 32)
            {
                if (parse_obj_face_triplet(token, &vi_[face_vertex_count], &ti_[face_vertex_count], &ni_[face_vertex_count]))
                    face_vertex_count++;
                token = strtok_r(NULL, " \t\r\n", &saveptr);
            }

            if (face_vertex_count < 3)
                continue;

            // Triangulate polygon faces using a fan around the first vertex.
            for (size_t i = 1; i + 1 < face_vertex_count; i++)
            {
                size_t tri[3] = {0, i, i + 1};
                bool valid_triangle = true;

                for (int k = 0; k < 3; k++)
                {
                    int v = vi_[tri[k]];
                    int t = ti_[tri[k]];
                    int n = ni_[tri[k]];

                    if (v < 1 || (size_t)v > v_count ||
                        t < 1 || (size_t)t > vt_count ||
                        n < 1 || (size_t)n > vn_count)
                    {
                        valid_triangle = false;
                        break;
                    }
                }

                if (!valid_triangle)
                    continue;

                if (!ensure_mesh_capacity(mesh, &capacity, vertex_idx + 3))
                {
                    free(temp_vertices);
                    free(temp_normals);
                    free(temp_texcoords);
                    fclose(file);
                    free(mesh->vertices);
                    free(mesh->indices);
                    free(mesh);
                    return NULL;
                }

                for (int k = 0; k < 3; k++)
                {
                    int v = vi_[tri[k]];
                    int t = ti_[tri[k]];
                    int n = ni_[tri[k]];

                    glm_vec3_copy(temp_vertices[v - 1], mesh->vertices[vertex_idx].position);
                    glm_vec3_copy(temp_normals[n - 1], mesh->vertices[vertex_idx].normal);
                    glm_vec2_copy(temp_texcoords[t - 1], mesh->vertices[vertex_idx].texcoord);
                    mesh->indices[vertex_idx] = vertex_idx;
                    vertex_idx++;
                }
            }
        }
    }

    free(temp_vertices);
    free(temp_normals);
    free(temp_texcoords);
    fclose(file);

    // Adjust vertex_count in case some faces were skipped
    mesh->vertex_count = vertex_idx;
    mesh->index_count = vertex_idx;

    return mesh;
}

Mesh *mesh_load_vmp(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return NULL;

    int version = 0;
    size_t vertex_stride = 0;
    size_t vertex_count = 0;
    size_t index_count = 0;

    if (fscanf(file, "vertex_stride %zu\n", &vertex_stride) != 1)
        goto fail;
    if (fscanf(file, "vertex_count %zu\n", &vertex_count) != 1)
        goto fail;
    if (fscanf(file, "index_count %zu\n", &index_count) != 1)
        goto fail;

    char line[64];
    if (!fgets(line, sizeof(line), file))
        goto fail; // consume "data_begin"

    Mesh *mesh = malloc(sizeof(Mesh));
    if (!mesh)
        goto fail;

    mesh->vertex_count = vertex_count;
    mesh->index_count = index_count;

    mesh->vertices = malloc(vertex_count * sizeof(Vertex));
    mesh->indices = malloc(index_count * sizeof(unsigned int));

    if (!mesh->vertices || !mesh->indices)
        goto fail_mesh;

    if (fread(mesh->vertices, vertex_stride, vertex_count, file) != vertex_count)
        goto fail_mesh;

    if (fread(mesh->indices, sizeof(unsigned int), index_count, file) != index_count)
        goto fail_mesh;

    fclose(file);
    return mesh;

fail_mesh:
    free(mesh->vertices);
    free(mesh->indices);
    free(mesh);

fail:
    fclose(file);
    return NULL;
}

void free_mesh(Mesh *mesh)
{
    if (!mesh)
        return;
    free(mesh->vertices);
    free(mesh->indices);
    free(mesh);
}

// Example helper: convert to OpenGL VBO format
float *mesh_to_opengl_format(const Mesh *mesh, size_t *out_size)
{
    if (!mesh)
        return NULL;
    *out_size = mesh->vertex_count * 8; // 3+3+2 floats per vertex
    float *data = malloc(*out_size * sizeof(float));
    for (size_t i = 0; i < mesh->vertex_count; i++)
    {
        size_t offset = i * 8;
        glm_vec3_copy(mesh->vertices[i].position, &data[offset]);
        glm_vec3_copy(mesh->vertices[i].normal, &data[offset + 3]);
        glm_vec2_copy(mesh->vertices[i].texcoord, &data[offset + 6]);
    }
    return data;
}

int main()
{
    const char *vertex_shader_source = read_file_into_string("assets/shaders/vertex.glsl");
    const char *fragment_shader_source = read_file_into_string("assets/shaders/fragment.glsl");

    glfwSetErrorCallback(error_callback);

    if (!glfwInit())
    {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return EXIT_FAILURE;
    }

    GLFWmonitor *primary = glfwGetPrimaryMonitor();
    const GLFWvidmode *mode = glfwGetVideoMode(primary);

    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);   // Create window hidden to set position before showing
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE); // Disable resizing for simplicity
    glfwWindowHint(GLFW_SAMPLES, 4);            // Enable multisampling for anti-aliasing
    GLFWwindow *window = glfwCreateWindow(1920, 1080, "Hello World Presents: GLFW OpenGL Cube", NULL, NULL);
    if (!window)
    {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        return EXIT_FAILURE;
    }
    if (!load_window_settings(window))
    {
        // If loading settings failed, center the window on the screen
        glfwSetWindowPos(window, (mode->width - 1920) / 2, (mode->height - 1080) / 2);
    }
    glfwShowWindow(window);
    glfwMakeContextCurrent(window);

    int version = gladLoadGL(glfwGetProcAddress);
    printf("GL %d.%d\n", GLAD_VERSION_MAJOR(version), GLAD_VERSION_MINOR(version));

    glEnable(GL_MULTISAMPLE); // Enable multisampling for anti-aliasing
    glEnable(GL_DEPTH_TEST);  // Ensure back faces are properly occluded

    int fb_width = 0;
    int fb_height = 0;
    glfwGetFramebufferSize(window, &fb_width, &fb_height);
    glViewport(0, 0, fb_width, fb_height);

    unsigned int vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex_shader, 1, &vertex_shader_source, NULL);
    glCompileShader(vertex_shader);

    int success;
    char infoLog[512];
    glGetShaderiv(vertex_shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        glGetShaderInfoLog(vertex_shader, 512, NULL, infoLog);
        fprintf(stderr, "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n%s\n", infoLog);
        return EXIT_FAILURE;
    }

    unsigned int fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment_shader, 1, &fragment_shader_source, NULL);
    glCompileShader(fragment_shader);

    glGetShaderiv(fragment_shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        glGetShaderInfoLog(fragment_shader, 512, NULL, infoLog);
        fprintf(stderr, "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n%s\n", infoLog);
        return EXIT_FAILURE;
    }

    unsigned int shader_program = glCreateProgram();
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    glLinkProgram(shader_program);

    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(shader_program, 512, NULL, infoLog);
        fprintf(stderr, "ERROR::SHADER::PROGRAM::LINKING_FAILED\n%s\n", infoLog);
        return EXIT_FAILURE;
    }

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    unsigned int transform_loc = glGetUniformLocation(shader_program, "transform");
    int texture_loc = glGetUniformLocation(shader_program, "ourTexture");

    // set up vertex data (and buffer(s)) and configure vertex attributes
    // ------------------------------------------------------------------
    // Mesh *mesh = load_obj("assets/models/sword simple.obj");
    Mesh *mesh = mesh_load_vmp("assets/models/mesh.vmp");
    if (!mesh)
    {
        fprintf(stderr, "Failed to load model\n");
        return EXIT_FAILURE;
    }
    size_t vertex_float_count = 0;
    float *vertex_data = mesh_to_opengl_format(mesh, &vertex_float_count);
    if (!vertex_data)
    {
        fprintf(stderr, "Failed to convert mesh to vertex buffer data\n");
        free_mesh(mesh);
        return EXIT_FAILURE;
    }

    unsigned int VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    // bind the Vertex Array Object first, then bind and set vertex buffer(s), and then configure vertex attributes(s).
    glBindVertexArray(VAO);

    // Bind and upload vertex data
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertex_float_count * sizeof(float), vertex_data, GL_STATIC_DRAW);

    // Bind and upload index data
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh->index_count * sizeof(unsigned int), mesh->indices, GL_STATIC_DRAW);

    // Position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    // Normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    // Texcoord
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    // note that this is allowed, the call to glVertexAttribPointer registered VBO as the vertex attribute's bound vertex buffer object so afterwards we can safely unbind
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // You can unbind the VAO afterwards so other VAO calls won't accidentally modify this VAO, but this rarely happens. Modifying other
    // VAOs requires a call to glBindVertexArray anyways so we generally don't unbind VAOs (nor VBOs) when it's not directly necessary.
    glBindVertexArray(0);

    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // set the texture wrapping parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); // set texture wrapping to GL_REPEAT (default wrapping method)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    // set texture filtering parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    Image *img = load_bmp("assets/textures/test.bmp");
    if (!img)
    {
        fprintf(stderr, "Failed to load texture\n");
        return EXIT_FAILURE;
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, img->width, img->height, 0, GL_RGB, GL_UNSIGNED_BYTE, img->data);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);
    free_image(img);

    glUseProgram(shader_program);
    glUniform1i(texture_loc, 0);

    while (!glfwWindowShouldClose(window))
    {
        glfwGetFramebufferSize(window, &fb_width, &fb_height);
        if (fb_height == 0)
            fb_height = 1;
        glViewport(0, 0, fb_width, fb_height);

        glClearColor(0.08f, 0.10f, 0.14f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);

        glUseProgram(shader_program);

        mat4 model;
        mat4 view;
        mat4 projection;
        mat4 vp;
        mat4 transform;

        glm_mat4_identity(model);
        glm_rotate(model, glm_rad(90.0f), (vec3){1.0f, 0.0f, 0.0f});
        glm_rotate(model, (float)glfwGetTime(), (vec3){0.0f, 0.0f, 1.0f});

        glm_mat4_identity(view);
        glm_translate(view, (vec3){0.0f, -0.25f, -4.0f});

        glm_perspective(glm_rad(45.0f), (float)fb_width / (float)fb_height, 0.1f, 100.0f, projection);
        glm_mat4_mul(projection, view, vp);
        glm_mat4_mul(vp, model, transform);

        glUniformMatrix4fv(transform_loc, 1, GL_FALSE, (const GLfloat *)transform);

        glBindVertexArray(VAO); // seeing as we only have a single VAO there's no need to bind it every time, but we'll do so to keep things a bit more organized
        glDrawElements(GL_TRIANGLES, (GLsizei)(mesh->index_count), GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    save_window_settings(window);

    glfwDestroyWindow(window);
    glfwTerminate();

    free(vertex_data);
    free_mesh(mesh);
    return EXIT_SUCCESS;
}