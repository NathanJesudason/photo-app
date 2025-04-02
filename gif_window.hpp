

#pragma once
#include "image_loader.hpp"
#include "imgui.h"
#include "common_window.hpp"
#include <string>
#include <iostream>
#include <chrono>


class gifWindow : public baseWindow {

    public:
        bool open;
        //TODO convert all GIF related things to a class, which the slideshow or image windows can open.
            // Potentially make common class for image, then derived class for GIF vs image or something?
        gifWindow(const char * fp) {
            //using filepath, load.
            filepath = std::string(fp);
            GIF_Data = new GIFData(fp);
            my_image_height = GIF_Data->image_height;
            my_image_width = GIF_Data->image_width;
            num_layers = GIF_Data->image_layers;

            // Create a OpenGL texture identifier
            my_image_texture = (GLuint *) malloc(sizeof(GLuint) * num_layers);
            glGenTextures(GIF_Data->image_layers, my_image_texture);
            for(int i = 0; i < GIF_Data->image_layers; i++){
                glBindTexture(GL_TEXTURE_2D, my_image_texture[i]);

                // Setup filtering parameters for display
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

                // Upload pixels into texture
                glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, my_image_width, my_image_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, GIF_Data->get_frame_image(i));
            }

            frame_start = std::chrono::steady_clock::now();
            open = true;

        }

        ~gifWindow(){
            glDeleteTextures(GIF_Data->image_layers, my_image_texture);
            delete my_image_texture;
            delete GIF_Data;
        }

        const char * getFilePath(){
            return filepath.c_str();
        }

        bool isTerminated() override{
            return !open;
        }

        void update() override{
            //update display
            if(open){
                std::string displayString = "img: ";
                displayString += filepath;
                ImGui::SetNextWindowSize(ImVec2(my_image_width + 30, my_image_height + 35));
                ImGui::Begin(displayString.c_str(), &this->open);
                ImGui::Image((ImTextureID)(intptr_t)my_image_texture[current_frame], ImVec2(my_image_width, my_image_height));
                ImGui::End();

                //check for frame update
                const auto diff = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - frame_start).count();
                if( diff >= GIF_Data->get_frame_delay(current_frame)){
                    //update
                    frame_start = std::chrono::steady_clock::now();
                    current_frame = (current_frame + 1) % num_layers;
                }
            }
        }

    private:
        int my_image_width = 0;
        int my_image_height = 0;
        int num_layers = 0;
        int current_frame = 0;
        GLuint* my_image_texture = nullptr;
        std::string filepath;
        GIFData* GIF_Data;
        std::chrono::_V2::steady_clock::time_point frame_start;


};