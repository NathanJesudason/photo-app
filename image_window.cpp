

#include "image_loader.cpp"
#include "imgui.h"
#include "common_window.cpp"
#include <string>
#include <iostream>


class imageWindow : public baseWindow {

    public:
        bool open;
        imageWindow(const char * fp): open(true), my_image_width(0), my_image_height(0), my_image_texture(0), filepath(fp) {
            //using filepath, load.

                bool ret = LoadTextureFromFile(filepath.c_str(), &my_image_texture, &my_image_width, &my_image_height);
                IM_ASSERT(ret);
        }

        ~imageWindow(){
            glDeleteTextures(1, &my_image_texture);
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
                ImGui::Begin(displayString.c_str(), &this->open);
                ImGui::Text("pointer = %x", my_image_texture);
                ImGui::Text("size = %d x %d", my_image_width, my_image_height);
                ImGui::Image((ImTextureID)(intptr_t)my_image_texture, ImVec2(my_image_width, my_image_height));
                ImGui::End();
            }
        }

    private:
        int my_image_width = 0;
        int my_image_height = 0;
        GLuint my_image_texture = 0;
        std::string filepath;


};