#include <SDL.h>
#include <SDL_opengl.h>
#include <iostream>

struct coords
{
    int x;
    int y;
};

struct coordsD
{
    double x;
    double y;
};


struct lines
{
    coords p1;
    coords p2;
};


GLuint do_DDA(GLuint texture, int height, int width, coords p1, coords p2){
    // Get line/vector
    coords newC;
    newC.x = p2.x - 1 - p1.x;
    newC.y = p2.y - 1 - p1.y;
    double mag = sqrt((newC.x*newC.x) + (newC.y*newC.y));
    double stepX = newC.x / mag;
    double stepY = newC.y / mag;

    unsigned char* imgPtr = new unsigned char[height * width * 4];
    glBindTexture(GL_TEXTURE_2D, texture);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, imgPtr);

    std::cout << "width and height: " << width << ", " << height << "\n";
    std::cout << "starting coord: " << p1.x << ", " << p1.y << "\n";
    std::cout << "ending coord: " << p2.x - 1 << ", " << p2.y - 1 << "\n";
    std::cout << "mag vector: " << stepX << ", " << stepY << "\n";



    // Copy the relevant pixels from the original image to the cropped image buffer
    for (coordsD lineIdx = {(double)p1.x, (double)p1.y}; lineIdx.y < p2.y; lineIdx.x += stepX, lineIdx.y += stepY) {
        std::cout << "coords: " << lineIdx.x << "start: " << p1.x << "\n";
        // Take coordinate and calculate location in image data
        int originalIndex = ((((int)lineIdx.y) * width) + ((int)lineIdx.x)) * 4;

        // Manipulate the pixels in the line
        ((unsigned char*)imgPtr)[originalIndex + 0] = 255;
        ((unsigned char*)imgPtr)[originalIndex + 1] = 255;
        ((unsigned char*)imgPtr)[originalIndex + 2] = 255;
        ((unsigned char*)imgPtr)[originalIndex + 3] = ((unsigned char*)imgPtr)[originalIndex + 3];
    }

    std::cout << "End\n";

    glBindTexture(GL_TEXTURE_2D, 0);

    GLuint newtexture;
    glGenTextures(1, &newtexture);
    glBindTexture(GL_TEXTURE_2D, newtexture);

    // Setup filtering parameters for display
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Upload pixels into texture
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glTexImage2D(GL_TEXTURE_2D, 0,  GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, imgPtr);

    glDeleteTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, 0);

    delete[] imgPtr;
    return newtexture;
}