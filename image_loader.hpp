#define _CRT_SECURE_NO_WARNINGS
#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image.h"
#include "stb_image_write.h"
#include <iostream>
#include <SDL.h>
#include <SDL_opengl.h>
#include "imgui.h"
#include <chrono>
#include "gif.h"

// Simple helper function to load an image into a OpenGL texture with common settings
bool LoadTextureFromMemory(const void* data, size_t data_size, GLuint* out_texture, int* out_width, int* out_height)
{
    // Load from file
    int image_width = 0;
    int image_height = 0;
    unsigned char* image_data = stbi_load_from_memory((const unsigned char*)data, (int)data_size, &image_width, &image_height, NULL, 4);
    if (image_data == NULL)
        return false;

    // Create a OpenGL texture identifier
    GLuint image_texture;
    glGenTextures(1, &image_texture);
    glBindTexture(GL_TEXTURE_2D, image_texture);

    // Setup filtering parameters for display
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Upload pixels into texture
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image_width, image_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image_data);
    stbi_image_free(image_data);

    *out_texture = image_texture;
    *out_width = image_width;
    *out_height = image_height;

    return true;
}

// Open and read a file, then forward to LoadTextureFromMemory()
bool LoadTextureFromFile(const char* file_name, GLuint* out_texture, int* out_width, int* out_height)
{
    FILE* f = fopen(file_name, "rb");
    if (f == NULL)
        return false;
    fseek(f, 0, SEEK_END);
    auto file_size = ftell(f);
    if (file_size == -1)
        return false;
    fseek(f, 0, SEEK_SET);
    void* file_data = IM_ALLOC(file_size);
    fread(file_data, 1, file_size, f);
    bool ret = LoadTextureFromMemory(file_data, file_size, out_texture, out_width, out_height);
    IM_FREE(file_data);
    return ret;
}

bool saveImageTextureToFile(const char* file_name, GLuint texture, int width, int height)
{
    // I believe we always have 4 channels for RGBA?
    unsigned char* imgPtr = new unsigned char[height * width * 4];
    glBindTexture(GL_TEXTURE_2D, texture);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, imgPtr);
    auto status = stbi_write_bmp(file_name, width, height, 4, imgPtr);
    delete[] imgPtr;

    if(status == 0)
        std::cout << "Saving failed!" << std::endl;

    return status;
}

bool saveGIFTextureToFile(const char* file_name, GLuint* texture, int* delays, int num_layers, int width, int height){
    bool status = true;
    GifWriter g;
    GifBegin(&g, file_name, width, height, delays[num_layers-1] / 10);
    unsigned char* imgPtr = new unsigned char[height * width * 4];
    for(int i = 0; i < num_layers; i++){
        glBindTexture(GL_TEXTURE_2D, texture[i]);
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, imgPtr);
        //delays are in millis, but this lib uses hundredths of a second so divide by 10 
        status &= GifWriteFrame(&g, imgPtr, width, height, delays[i] / 10);   
    }
	GifEnd(&g);
    delete[] imgPtr;
    if(!status)
        std::cout << "Saving failed!" << std::endl;
    return status;
}

class CommonImage {
    public:
        virtual int getDelayMillis() = 0;
        virtual GLuint getImage() = 0;
        virtual void setImage(GLuint) = 0;
        virtual ~CommonImage() = default;
        const char* file_name;
        int image_width;
        int image_height;
};

class ImageData: public CommonImage {
    public:
        ImageData(const char* file_name = nullptr){
            bool ret = LoadTextureFromFile(file_name, &my_image_texture, &image_width, &image_height);
            IM_ASSERT(ret);
        }

        int getDelayMillis() override {
            return 5000;
        }

        GLuint getImage(){
            return my_image_texture;
        }

        void setImage(GLuint newTexture){
            my_image_texture = newTexture;
        }

        ~ImageData(){
            glDeleteTextures(1, &my_image_texture);
        }

        GLuint my_image_texture = 0;
};

class GIFData : public CommonImage {
    public:
        GIFData(const char* file_name = nullptr){
            //Load data from file
            if(file_name == nullptr)
                return;
            FILE* f = fopen(file_name, "rb");
            if (f == NULL)
                return;
            fseek(f, 0, SEEK_END);
            auto file_size = ftell(f);
            if (file_size == -1)
                return;
            fseek(f, 0, SEEK_SET);
            void* file_data = IM_ALLOC(file_size);
            fread(file_data, 1, file_size, f);

            //get image data from file data
            image_data = stbi_load_gif_from_memory((const unsigned char*)file_data, (int)file_size, &delays, &image_width, &image_height, &image_layers, NULL, 4);
            IM_FREE(file_data);

            my_image_texture = (GLuint *) malloc(sizeof(GLuint) * image_layers);
            glGenTextures(image_layers, my_image_texture);
            for(int i = 0; i < image_layers; i++){
                glBindTexture(GL_TEXTURE_2D, my_image_texture[i]);

                // Setup filtering parameters for display
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

                // Upload pixels into texture
                glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image_width, image_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, get_frame_image(i));
            }

            frame_start = std::chrono::steady_clock::now();
        }

        ~GIFData(){
            if(image_data != nullptr)
                stbi_image_free(image_data);
            glDeleteTextures(image_layers, my_image_texture);
            delete my_image_texture;
        }

        int get_frame_delay(int frame) {
            if(frame > image_layers)
                return -1;
            return delays[frame];
        }

        //Using frame_delays and current_frame, get current Frame
        GLuint getImage(){

            //check for frame update
            const auto diff = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - frame_start).count();
            if( diff >= get_frame_delay(current_frame)){
                //update
                frame_start = std::chrono::steady_clock::now();
                current_frame = (current_frame + 1) % image_layers;
            }

            return my_image_texture[current_frame];
        }

        void setImage(GLuint newTexture){
            my_image_texture[current_frame] = newTexture;
        }

        unsigned char *get_frame_image(int frame) {
            if(frame > image_layers)
                return nullptr;
            return image_data + (image_width * image_height * 4 * frame);
        }

        int getDelayMillis(){
            int acc_delay = 0;
            for(int i = 0; i < image_layers; i++){
                acc_delay += delays[i];
            }
            return acc_delay;
        }


        int image_layers = 0;
        int *delays;
        unsigned char* image_data = nullptr;
        GLuint* my_image_texture = nullptr;
        std::chrono::_V2::steady_clock::time_point frame_start;
        int current_frame = 0;

};

#endif