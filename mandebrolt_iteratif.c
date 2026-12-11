#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <sys/time.h>
#include <math.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "lib_stb_image/stb_image_write.h"
const int width  = 2000;
const int height = 2000;
const int nbChannels = 3; // RGB
const int Nmax = 1000;
const double x_max = 0.5;
const double x_min = -2;
const double y_max = 1.25;
const double y_min = -1.25;

void mandelbrot(int x, int y, unsigned char *img){
    int idx = (y * width + x) * nbChannels;

    img[idx + 0] = (unsigned char)(x * 255 / (width - 1));            // R : dégradé horizontal
    img[idx + 1] = (unsigned char)(y * 255 / (height - 1));           // G : dégradé vertical
    img[idx + 2] = (unsigned char)(255 - x * 255 / (width - 1));      // B : dégradé horizontal inversé
    
    double a = x_min+(double)x*((x_max-x_min)/height);
    double b = y_min+(double)y*((y_max-y_min)/width);
    
    int n = 0;
    double x_ = 0.0;
    double y_ = 0.0;
    while (n < Nmax && x_*x_ + y_*y_ <= 4.0) { /* tant que c ne s’est pas échappé */
        double xt = x_*x_ - y_*y_ + a;
        y_ = 2.0*x_*y_ + b;
        x_ = xt;
        n++;
    }
    
    if (n == Nmax){
        img[idx + 0] = (unsigned char)(255);            // R : dégradé horizontal
        img[idx + 1] = (unsigned char)(255);           // G : dégradé vertical
        img[idx + 2] = (unsigned char)(255);          // B : dégradé horizontal inversé 
    
    }
    else{
        double t = sqrt((double)n/Nmax);
        double R = 255 * 9 * (1 - t) * t*t*t;
        double G= 255 * 15 * (1 - t)* (1-t) * t*t;
        double B = 255 * 8.5 * (1 - t)* (1-t)* (1-t) *t;
        img[idx + 0] = (unsigned char)(R);            // R : dégradé horizontal
        img[idx + 1] = (unsigned char)(G);           // G : dégradé vertical
        img[idx + 2] = (unsigned char)(B);          // B : dégradé horizontal inversé
    }
}

void mandel_line(int y, unsigned char *img){
    #pragma omp parallel for
    for (int x = 0; x < width; x++)
        {
            mandelbrot(x, y, img);
        
        }
}

int main(void)
{
    double temp_initial = omp_get_wtime();

    // Buffer de pixels : 3 octets (R, G, B) par pixel.
    unsigned char *img = (unsigned char *)malloc(width * height * nbChannels);
    if (img == NULL)
    {
        printf("Allocation failed\n");
        return EXIT_FAILURE;
    }
    
    // Remplissage : la couleur dépend de la position (x, y).
    #pragma omp parallel for
    for (int y = 0; y < height; y++)
    {
        #pragma omp task
        {
            mandel_line(y, img);
        }
    }
    printf("we did it, just need to save, timestamp:%f", omp_get_wtime()-temp_initial);
    // Écriture du PNG.
    // Arguments : chemin, largeur, hauteur, nb de canaux, données, taille d'une ligne en octets (stride).
    int ok = stbi_write_png("mandelbrot.png", width, height, nbChannels, img, width * nbChannels);
    if (!ok)
    {
        printf("Cannot write image\n");
        free(img);
        return EXIT_FAILURE;
    }

    printf("Image written: gradient.png (%dx%d)\n", width, height);
    printf("time taken: %f\n", omp_get_wtime()-temp_initial);
    free(img);
    return EXIT_SUCCESS;
}
