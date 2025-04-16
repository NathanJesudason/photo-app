#pragma once
#include "image_loader.hpp"
#include "imgui.h"
#include "common_window.hpp"
#include <string>
#include <SDL.h>
#include <SDL_opengl.h>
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
                if (ImGui::Button("Cropping"))
                    cropping = true;
                if(cropping)
                {
                    ImGui::SameLine();
                    if(new_image_width < 0)
                        new_image_width = 0;
                    if(new_image_width > my_image_width)
                        new_image_width = my_image_width;
                    ImGui::InputInt("width", &new_image_width);
                    if(new_image_height < 0)
                        new_image_height = 0;
                    if(new_image_height > my_image_height)
                        new_image_height = my_image_height;
                    ImGui::InputInt("height", &new_image_height);
                    if(ImGui::Button("Finish"))
                    {
                        GLuint oldTexture = image->getImage();
                        
                        unsigned char* imgPtr = new unsigned char[my_image_height * my_image_width * 4];
                        glBindTexture(GL_TEXTURE_2D, image->getImage());
                        std::cout << "Getting image data" << std::endl;
                        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, imgPtr);

                        // Allocate memory for the cropped image
                        unsigned char* croppedImgPtr = new unsigned char[new_image_width * new_image_height * 4];

                        // Copy the relevant pixels from the original image to the cropped image buffer
                        for (int y = 0; y < new_image_height; ++y) {
                            for (int x = 0; x < new_image_width; ++x) {
                                // Calculate the index in the original image
                                int originalIndex = ((0 + y) * my_image_width + (0 + x)) * 4;

                                // Calculate the index in the cropped image
                                int croppedIndex = (y * new_image_width + x) * 4;

                                // Copy the pixel data (RGBA)
                                ((unsigned char*)croppedImgPtr)[croppedIndex + 0] = ((unsigned char*)imgPtr)[originalIndex + 0];  // R
                                ((unsigned char*)croppedImgPtr)[croppedIndex + 1] = ((unsigned char*)imgPtr)[originalIndex + 1];  // G
                                ((unsigned char*)croppedImgPtr)[croppedIndex + 2] = ((unsigned char*)imgPtr)[originalIndex + 2];  // B
                                ((unsigned char*)croppedImgPtr)[croppedIndex + 3] = ((unsigned char*)imgPtr)[originalIndex + 3];  // A
                            }
                        }

                        std::cout << "Creating sub image" << std::endl;
                        glBindTexture(GL_TEXTURE_2D, 0);

                        GLuint newtexture;
                        glGenTextures(1, &newtexture);
                        glBindTexture(GL_TEXTURE_2D, newtexture);

                        // Setup filtering parameters for display
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

                        // Upload pixels into texture
                        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
                        glTexImage2D(GL_TEXTURE_2D, 0,  GL_RGBA, new_image_width, new_image_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, croppedImgPtr);

                        image->setImage(newtexture);
                        glDeleteTextures(1, &oldTexture);
                        glBindTexture(GL_TEXTURE_2D, 0);
                        my_image_width = new_image_width;
                        my_image_height = new_image_height;
                        delete[] imgPtr;
                        delete[] croppedImgPtr;
                        cropping = false;
                    }
                }

                ImVec2 child_origin = ImGui::GetCursorScreenPos();

                ImGui::Image((ImTextureID)(intptr_t)image->getImage(), ImVec2(my_image_width, my_image_height));
                if(cropping)
                {
                ImDrawList* draw_list = ImGui::GetWindowDrawList();

                draw_list->AddRect(ImVec2(child_origin.x, child_origin.y), ImVec2(child_origin.x + my_image_width, child_origin.y + my_image_height), IM_COL32(255, 255, 255, 255));

                draw_list->AddLine(ImVec2(child_origin.x + new_image_width, child_origin.y), ImVec2(child_origin.x + new_image_width, child_origin.y + new_image_height), (ImU32)(0xC250B74B));
                draw_list->AddLine(ImVec2(child_origin.x, child_origin.y + new_image_height), ImVec2(child_origin.x + new_image_width, child_origin.y + new_image_height), (ImU32)(0xC250B74B));

                }
                ImGui::End();
            }
        }

    private:
        std::unique_ptr<CommonImage> image;
        int new_image_width = 0;
        int new_image_height = 0;
        int my_image_width = 0;
        int my_image_height = 0;
        std::string filepath;
        bool cropping = false;
};