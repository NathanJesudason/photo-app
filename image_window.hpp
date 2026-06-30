#pragma once
#include "image_loader.hpp"
#include "imgui.h"
#include "common_window.hpp"
#include <string>
#include <SDL.h>
#include <SDL_opengl.h>
#include <iostream>
#include "lines.cpp"


class imageWindow : public baseWindow {

    public:
        bool open;
        bool pendingClose;
        bool lineDrawing;
        bool firstInput;
        coords p1, p2;
        imageWindow(const char * fp): open(true), pendingClose(false), lineDrawing(false), firstInput(false), filepath(fp) {
            //using filepath, load.
            auto str = filepath.find_last_of(".");
            saveDialog.SetTitle("save");
            if(filepath.substr(str+1) == "gif")
            {
                image = std::make_unique<GIFData>(filepath.c_str());
                saveDialog.SetTypeFilters({".gif"});
                isGIF = true;
            }
            else
            {
                image = std::make_unique<ImageData>(filepath.c_str());
                saveDialog.SetTypeFilters({".bmp"});
                isGIF = false;
            }
            my_image_width = image->image_width;
            my_image_height = image->image_height;
            new_image_height = my_image_height;
            new_image_width = my_image_width;
        }

        const char * getFilePath(){
            return filepath.c_str();
        }

        bool isTerminated() override{
            return !open;
        }

        void update() override{
            std::string displayString = "img: ";
            displayString += filepath;
            if (dirty)
                displayString += "*";
            bool beginWindow = ImGui::Begin(displayString.c_str(), &this->open);
            // check if changes have been made and user tries to close
            if (!open && !pendingClose && dirty){
                open = true;
                pendingClose = true;
            }

            if (pendingClose)
            {    
                ImGui::OpenPopup("ConfirmClose");
                if (ImGui::BeginPopupModal("ConfirmClose", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
                {
                    ImGui::TextUnformatted("Are you sure you want to close?");
                    if (ImGui::Button("Cancel")) {
                        ImGui::CloseCurrentPopup();
                        // keep open = true (already)
                        pendingClose = false;    
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("Close")) {
                        open = false; // this will close the ImGui window 
                        ImGui::CloseCurrentPopup();
                        pendingClose = false;    
                    }
                ImGui::EndPopup();
                }
            }


            //update display
            if(beginWindow){
                ImGui::Text("size = %d x %d", my_image_width, my_image_height);
                if(ImGui::Button("Save"))
                {
                    saveDialog.Open();
                    saving = true;
                }
                if(!cropping)
                    if (ImGui::Button("Cropping"))
                        cropping = true;
                if(cropping)
                    if (ImGui::Button("Cancel"))
                        cropping = false;
                ImGui::SameLine();
                if(!lineDrawing){
                    if (ImGui::Button("Draw!"))
                        lineDrawing = true;
                }
                else if(lineDrawing){
                    if (ImGui::Button("Stop!"))
                        lineDrawing = false;
                }
                if(cropping)
                {
                    ImGui::SameLine();
                    if(ImGui::Button("Finish"))
                    {
                        //Check type (TODO see if this doesn't need to be checked here and use isGIF instead)
                        GIFData* gd = dynamic_cast<GIFData*>(image.get());
                        if(gd == nullptr)
                        {
                            GLuint oldTexture = image->getImage();
                            image->setImage(cropImageTexture(oldTexture));
                        }
                        else
                        {
                            for(int i = 0; i < gd->image_layers; i++)
                            {
                                gd->my_image_texture[i]=cropImageTexture(gd->my_image_texture[i]);
                            }
                            gd->frame_start = std::chrono::steady_clock::now();
                        }
                        my_image_width = new_image_width;
                        my_image_height = new_image_height;
                        cropping = false;
                        dirty = true;
                    }

                    // Sliders for Lines and such
                    ImGui::InvisibleButton("##padded-text", ImVec2(ImGui::GetFontSize(), ImGui::GetFontSize()));
                    ImGui::SameLine();
                    ImGui::SetNextItemWidth(my_image_width);
                    ImGui::SliderInt("##TOP", &input_dist_left, 0, my_image_width - 1);
                    ImGui::VSliderInt("##", ImVec2(ImGui::GetFontSize(), my_image_height), &input_dist_top, my_image_height - 1, 0, "%d", ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_NoInput);
                    ImGui::SameLine();
                    
                }

                ImVec2 child_origin = ImGui::GetCursorScreenPos();
                ImGuiIO& io = ImGui::GetIO();

                if(lineDrawing && ImGui::IsMouseReleased(0)){
                    if(ImGui::IsMousePosValid() ){
                        bool inImageRegion = io.MousePos.x - child_origin.x < my_image_width && io.MousePos.y - child_origin.y < my_image_height && io.MousePos.x - child_origin.x > 0 && io.MousePos.y - child_origin.y > 0;
                        if(inImageRegion && !firstInput)
                        {
                            firstInput = true;
                            p1 = {(int)(io.MousePos.x - child_origin.x), (int)(io.MousePos.y - child_origin.y) };
                        }
                        else if (inImageRegion)
                        {
                            p2 = {(int)(io.MousePos.x - child_origin.x), (int)(io.MousePos.y - child_origin.y) };
                            lineDrawing = false;
                            firstInput = false;
                            GLuint oldTex = image->getImage();
                            image->setImage(do_DDA(oldTex, my_image_height, my_image_width, p1, p2));
                        }
                    }
                }

                ImGui::Image((ImTextureID)(intptr_t)image->getImage(), ImVec2(my_image_width, my_image_height));
                if(cropping)
                {
                ImGui::SameLine();
                ImGui::VSliderInt("##xx", ImVec2(ImGui::GetFontSize(), my_image_height), &input_dist_bot, 0, my_image_height - 1, "%d", ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_NoInput);
                ImGui::InvisibleButton("##padded-text2", ImVec2(ImGui::GetFontSize(), ImGui::GetFontSize()));
                ImGui::SameLine();
                ImGui::SetNextItemWidth(my_image_width);
                ImGui::SliderInt("##BOTTOM", &input_dist_right, my_image_width - 1, 0);
                ImDrawList* draw_list = ImGui::GetWindowDrawList();

                // Update values if valid
                if(my_image_width - input_dist_left - input_dist_right > 0){
                    dist_left = input_dist_left;
                    dist_right = input_dist_right;
                } else {
                    if(dist_left != input_dist_left){
                        dist_left = my_image_width - dist_right - 1;
                        input_dist_left = dist_left;
                    }
                    if(dist_right != input_dist_right){
                        dist_right = my_image_width - dist_left - 1;
                        input_dist_right = dist_right;
                    }
                }

                if(my_image_height - input_dist_bot - input_dist_top > 0){
                    dist_bot = input_dist_bot;
                    dist_top = input_dist_top;
                } else {
                    if(dist_bot != input_dist_bot){
                        dist_bot = my_image_height - dist_top - 1;
                        input_dist_bot = dist_bot;
                    }
                    if(dist_top != input_dist_top){
                        dist_top = my_image_height - dist_bot - 1;
                        input_dist_top = dist_top;
                    }
                }


                draw_list->AddRect(ImVec2(child_origin.x, child_origin.y), ImVec2(child_origin.x + my_image_width, child_origin.y + my_image_height), IM_COL32(255, 255, 255, 255));

                // Dist from right
                draw_list->AddLine(ImVec2(child_origin.x + my_image_width - dist_right, child_origin.y + dist_top), ImVec2(child_origin.x + my_image_width - dist_right, child_origin.y + my_image_height - dist_bot), (ImU32)(0xC250B74B), 2.0F);
                // Dist from bottom
                draw_list->AddLine(ImVec2(child_origin.x + dist_left, child_origin.y + my_image_height - dist_bot), ImVec2(child_origin.x + my_image_width - dist_right, child_origin.y + my_image_height - dist_bot), (ImU32)(0xC250B74B), 2.0F);
                // Dist from top
                draw_list->AddLine(ImVec2(child_origin.x + dist_left, child_origin.y + dist_top), ImVec2(child_origin.x + my_image_width - dist_right, child_origin.y + dist_top), (ImU32)(0xC250B74B), 2.0F);
                // Dist from left
                draw_list->AddLine(ImVec2(child_origin.x + dist_left, child_origin.y + dist_top), ImVec2(child_origin.x + dist_left, child_origin.y + my_image_height - dist_bot), (ImU32)(0xC250B74B), 2.0F);
                }
                ImGui::End();

                saveDialog.Display();

                if(saveDialog.HasSelected())
                {           
                    auto filename = saveDialog.GetSelected();
                    // Check if file exists
                    if(std::filesystem::exists(filename)){
                        ImGui::OpenPopup("Delete?");
                    }
                    else
                    {
                        saveImageToFile(filename.c_str());
                    }
                    if (ImGui::BeginPopupModal("Delete?", NULL, ImGuiWindowFlags_AlwaysAutoResize))
                    {
                        ImGui::Text("Overwrite file?");
                        ImGui::Separator();

                        if (ImGui::Button("OK", ImVec2(120, 0))) { 
                            ImGui::CloseCurrentPopup(); 
                            saveImageToFile(filename.c_str());
                            }
                        ImGui::SetItemDefaultFocus();
                        ImGui::SameLine();
                        if (ImGui::Button("Cancel", ImVec2(120, 0))) { saveDialog.Open(); ImGui::CloseCurrentPopup(); }
                        ImGui::EndPopup();
                    }
                }

            }
        }

    private:
        void saveImageToFile(const char* fs){
            if(isGIF){
                GIFData* gd = dynamic_cast<GIFData*>(image.get());
                saveGIFTextureToFile(fs, gd->my_image_texture, gd->delays, gd->image_layers, my_image_width, my_image_height);
            } else {
                saveImageTextureToFile(fs, image->getImage(), my_image_width, my_image_height);
            }
            filepath = fs;
            saveDialog.ClearSelected();
            saveDialog.Close();
            dirty = false;
        }

        GLuint cropImageTexture(GLuint oldTexture){            
            unsigned char* imgPtr = new unsigned char[my_image_height * my_image_width * 4];
            glBindTexture(GL_TEXTURE_2D, oldTexture);
            glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, imgPtr);

            // Allocate memory for the cropped image
            new_image_width = my_image_width - dist_left - dist_right;
            new_image_height = my_image_height - dist_bot - dist_top;
            unsigned char* croppedImgPtr = new unsigned char[new_image_width * new_image_height * 4];

            // Copy the relevant pixels from the original image to the cropped image buffer
            for (int y = 0; y < new_image_height; ++y) {
                for (int x = 0; x < new_image_width; ++x) {
                    // Calculate the index in the original image
                    int originalIndex = ((dist_top + y) * my_image_width + (dist_left + x)) * 4;

                    // Calculate the index in the cropped image
                    int croppedIndex = (y * new_image_width + x) * 4;

                    // Copy the pixel data for each frame (RGBA)
                    ((unsigned char*)croppedImgPtr)[croppedIndex + 0] = ((unsigned char*)imgPtr)[originalIndex + 0];
                    ((unsigned char*)croppedImgPtr)[croppedIndex + 1] = ((unsigned char*)imgPtr)[originalIndex + 1];
                    ((unsigned char*)croppedImgPtr)[croppedIndex + 2] = ((unsigned char*)imgPtr)[originalIndex + 2];
                    ((unsigned char*)croppedImgPtr)[croppedIndex + 3] = ((unsigned char*)imgPtr)[originalIndex + 3];
                }
            }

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

            glDeleteTextures(1, &oldTexture);
            glBindTexture(GL_TEXTURE_2D, 0);
            delete[] imgPtr;
            delete[] croppedImgPtr;
            return newtexture;
        }

        std::unique_ptr<CommonImage> image;
        int new_image_width = 0;
        int new_image_height = 0;
        int my_image_width = 0;
        int my_image_height = 0;
        std::string filepath;
        bool cropping = false;
        bool dirty = false;
        bool saving = false;
        bool isGIF = false;

        int dist_left = 0;
        int dist_right = 0;
        int dist_top = 0;
        int dist_bot = 0;

        int input_dist_left = 0;
        int input_dist_right = 0;
        int input_dist_top = 0;
        int input_dist_bot = 0;

        ImGui::FileBrowser saveDialog = ImGui::FileBrowser(ImGuiFileBrowserFlags_EnterNewFilename);
};