#pragma once
#include "image_loader.hpp"
#include "common_window.hpp"
#include <vector>
#include <string>
#include <ctime>
#include <memory>


//Takes a vector of filepaths to images and presents them as a slideshow
class slideshowWindow : public baseWindow {
    public:
        slideshowWindow(std::vector<std::string> fns){
            for(auto fn : fns){
                auto str = fn.find_last_of(".");
                if(fn.substr(str+1) == "gif")
                    images.push_back(std::make_unique<GIFData>(fn.c_str()));
                else
                    images.push_back(std::make_unique<ImageData>(fn.c_str()));
            }
            t = std::chrono::steady_clock::now();
        }
/*         slideshowWindow(std::vector<std::string> fps) : filepaths(fps){
            bool ret = LoadTextureFromFile(filepaths.at(0).c_str(), &my_image_texture, &my_image_width, &my_image_height);
            IM_ASSERT(ret);
            t = std::time(nullptr);
        }; */

        bool isTerminated() override {
            return !open;
        }

        void update() override {
            //For now not going to use polling/single-thread, but could move to async in future...
/*             if(open){
                //check if it's time to load new image
                if(std::time(nullptr) - t >= (std::time_t) 10){
                    currentIndex++;
                    auto fp = filepaths.at(currentIndex % filepaths.size());
                    bool ret = LoadTextureFromFile(fp.c_str(), &my_image_texture, &my_image_width, &my_image_height);
                    IM_ASSERT(ret);
                    t = std::time(nullptr);
                }
                ImGui::Begin("slideshow", &this->open);
                ImGui::Text("pointer = %x", my_image_texture);
                ImGui::Text("size = %d x %d", my_image_width, my_image_height);
                ImGui::Image((ImTextureID)(intptr_t)my_image_texture, ImVec2(my_image_width, my_image_height));
                ImGui::End();
            } */

           if(open){
             //check if it's time to load new image
             auto diff = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t).count();
             if(diff >= images[currentIndex]->getDelayMillis()){
                currentIndex++;
                currentIndex = currentIndex % images.size();
                t = std::chrono::steady_clock::now();
             }
                ImGui::Begin("slideshow", &this->open);
                ImGui::Text("size = %d x %d", images.at(currentIndex)->image_width, images.at(currentIndex)->image_height);
                ImGui::Image((ImTextureID)(intptr_t)images.at(currentIndex)->getImage(), ImVec2(images.at(currentIndex)->image_width, images.at(currentIndex)->image_height));
                ImGui::End();
           }
        }

    private:
        bool open = true;
        std::vector<std::unique_ptr<CommonImage>> images; 
        int currentIndex = 0;
        std::chrono::_V2::steady_clock::time_point t;
};