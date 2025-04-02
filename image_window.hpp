#pragma once
#include "image_loader.hpp"
#include "imgui.h"
#include "common_window.hpp"
#include <string>
#include <iostream>


class imageWindow : public baseWindow {

    public:
        bool open;
        imageWindow(const char * fp): open(true), filepath(fp) {
            //using filepath, load.
                auto str = filepath.find_last_of(".");
                if(filepath.substr(str+1) == "gif")
                    image = std::make_unique<GIFData>(filepath.c_str());
                else
                    image = std::make_unique<ImageData>(filepath.c_str());
                my_image_width = image->image_width;
                my_image_height = image->image_height;
                
/*                 bool ret = LoadTextureFromFile(filepath.c_str(), &my_image_texture, &my_image_width, &my_image_height);
                IM_ASSERT(ret); */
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
                ImGui::Text("size = %d x %d", my_image_width, my_image_height);
                ImGui::Image((ImTextureID)(intptr_t)image->getImage(), ImVec2(my_image_width, my_image_height));
                ImGui::End();
            }
        }

    private:
        std::unique_ptr<CommonImage> image;
        int my_image_width = 0;
        int my_image_height = 0;
        std::string filepath;


};