#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <sys/time.h>
#include <math.h>

// gcc -fopenmp -o mandelbrolt_iteratif.out mandelbrolt_iteratif.c -lm

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define NB_CHANNELS 3
#define RED 0
#define GREEN 1
#define BLUE 2

#include "lib_stb_image/stb_image_write.h"
const int width  = 2000;
const int height = 2000;
const int Nmax = 1000;
const double x_max = 0.5;
const double x_min = -2;
const double y_max = 1.25;
const double y_min = -1.25;

void mandelbrot(int x, int y, unsigned char *img){
    // computes the index of the pixel in the image
    int pixelIndex = (y * width + x) * NB_CHANNELS;
    
    // creates the complex seed for this pixel (a+bi)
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
    
    if (n == Nmax){ // pixels inside the fractel are white
        img[pixelIndex + RED] = (unsigned char)(255);
        img[pixelIndex + GREEN] = (unsigned char)(255);
        img[pixelIndex + BLUE] = (unsigned char)(255);
    }
    else{ // pixels outside the fractal get a color based on the number of iterations
        double t = sqrt((double)n/Nmax);
        double R = 255 * 9 * (1 - t) * t*t*t;
        double G = 255 * 15 * (1 - t) * (1-t) * t*t;
        double B = 255 * 8.5 * (1 - t) * (1-t) * (1-t) * t;
        img[pixelIndex + RED] = (unsigned char)(R);
        img[pixelIndex + GREEN] = (unsigned char)(G);
        img[pixelIndex + BLUE] = (unsigned char)(B);
    }
}

void mandel_line(int y, unsigned char *img){
    for (int x = 0; x < width; x++)
    {
        mandelbrot(x, y, img);
    }
}

int main(void)
{
    double temp_initial = omp_get_wtime();

    // Buffer de pixels : 3 octets (R, G, B) par pixel.
    unsigned char *img = (unsigned char *)malloc(width * height * NB_CHANNELS);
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
    #pragma omp taskwait
    printf("we did it, just need to save, timestamp:%f", omp_get_wtime()-temp_initial);
    // Écriture du PNG.
    // Arguments : chemin, largeur, hauteur, nb de canaux, données, taille d'une ligne en octets (stride).
    int ok = stbi_write_png("mandelbrot.png", width, height, NB_CHANNELS, img, width * NB_CHANNELS);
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
