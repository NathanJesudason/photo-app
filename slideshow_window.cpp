#include "image_loader.cpp"
#include "common_window.cpp"
#include <vector>
#include <string>
#include <ctime>


//Takes a vector of filepaths to images and presents them as a slideshow
class slideshowWindow : public baseWindow {
    public:
        slideshowWindow(std::vector<std::string> fps) : filepaths(fps){
            bool ret = LoadTextureFromFile(filepaths.at(0).c_str(), &my_image_texture, &my_image_width, &my_image_height);
            IM_ASSERT(ret);
            t = std::time(nullptr);
        };

        ~slideshowWindow(){
            glDeleteTextures(1, &my_image_texture);
        }

        bool isTerminated() override {
            return !open;
        }

        void update() override {
            //For now not going to use polling/single-thread, but could move to async in future...
            if(open){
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
            }
        }

    private:
        bool open = true;
        int my_image_width = 0;
        int my_image_height = 0;
        GLuint my_image_texture = 0;
        std::vector<std::string> filepaths;
        int currentIndex = 0;
        std::time_t t;
};