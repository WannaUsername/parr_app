#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <sys/time.h>
#include <math.h>

// gcc -fopenmp -o mandelbrolt_omp.out mandelbrolt_omp.c -lm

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

void mandelbrot_pixel(int x, int y, unsigned char *img){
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
void mandelbrot_line(int y, unsigned char *img){
    for (int x = 0; x < width; x++)
    {
        mandelbrot_pixel(x, y, img);
    }
}
void mandelbrot_loop_tasks(int nb_threads, unsigned char *img){
    #pragma omp parallel for num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        #pragma omp task
        {
            mandelbrot_line(y, img);
        }
    }
    #pragma omp taskwait
}
void mandelbrot_loop_static(int nb_threads, unsigned char *img){
    #pragma omp parallel for schedule(static) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
void mandelbrot_loop_static_1(int nb_threads, unsigned char *img){
    #pragma omp parallel for schedule(static, 1) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
void mandelbrot_loop_dynamic_1(int nb_threads, unsigned char *img){
    #pragma omp parallel for schedule(dynamic, 1) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
void mandelbrot_loop_dynamic_2(int nb_threads, unsigned char *img){
    #pragma omp parallel for schedule(dynamic, 2) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
void mandelbrot_loop_dynamic_4(int nb_threads, unsigned char *img){
    #pragma omp parallel for schedule(dynamic, 4) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
void mandelbrot_loop_dynamic_8(int nb_threads, unsigned char *img){
    #pragma omp parallel for schedule(dynamic, 8) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
void mandelbrot_loop_dynamic_16(int nb_threads, unsigned char *img){
    #pragma omp parallel for schedule(dynamic, 16) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
void mandelbrot_loop_guided(int nb_threads, unsigned char *img){
    #pragma omp parallel for schedule(guided) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
unsigned char* mandelbrot_image(int nb_threads, void (*mandelbrot_loop)(int, unsigned char*)){
    // Buffer de pixels : 3 octets (R, G, B) par pixel.
    unsigned char *img = (unsigned char *)malloc(width * height * NB_CHANNELS);
    if (img == NULL)
    {
        printf("Allocation failed\n");
        exit(EXIT_FAILURE);
    }

    mandelbrot_loop(nb_threads, img);

    return img;
}

void make_png(int nb_threads) {
    printf("Nb thread used: %d\n", nb_threads);

    double temps_initial = omp_get_wtime();
    unsigned char *img = mandelbrot_image(nb_threads, mandelbrot_loop_tasks);
    
    printf("Image generated in %fs\n", omp_get_wtime()-temps_initial);
    // Écriture du PNG.
    // Arguments : chemin, largeur, hauteur, nb de canaux, données, taille d'une ligne en octets (stride).
    int ok = stbi_write_png("mandelbrot.png", width, height, NB_CHANNELS, img, width * NB_CHANNELS);
    if (!ok)
    {
        printf("Cannot write image\n");
        free(img);
        exit(EXIT_FAILURE);
    }
    
    printf("Image generated and written in %fs\n", omp_get_wtime()-temps_initial);
    printf("Image written: gradient.png (%dx%d)\n", width, height);
    free(img);
}
double benchmark(int nb_threads, int nb_runs, void (*mandelbrot_loop)(int, unsigned char*)) {
    double temps_moyen = 0;
    for (int i = 0; i < nb_runs; i++) {
        double temps_initial = omp_get_wtime();
        free(mandelbrot_image(nb_threads, mandelbrot_loop));
        temps_moyen += omp_get_wtime()-temps_initial;
    }
    return temps_moyen / nb_runs;
}
void make_benchmark(int nb_threads, int nb_runs) {
    printf("Nb thread used: %d\n", nb_threads);
    printf("Nb runs used: %d\n", nb_runs);

    printf("schedule(static)     : average of %fs\n", benchmark(nb_threads, nb_runs, mandelbrot_loop_static));
    printf("schedule(static, 1)  : average of %fs\n", benchmark(nb_threads, nb_runs, mandelbrot_loop_static_1));
    printf("schedule(dynamic, 1) : average of %fs\n", benchmark(nb_threads, nb_runs, mandelbrot_loop_dynamic_1));
    printf("schedule(dynamic, 2) : average of %fs\n", benchmark(nb_threads, nb_runs, mandelbrot_loop_dynamic_2));
    printf("schedule(dynamic, 4) : average of %fs\n", benchmark(nb_threads, nb_runs, mandelbrot_loop_dynamic_4));
    printf("schedule(dynamic, 8) : average of %fs\n", benchmark(nb_threads, nb_runs, mandelbrot_loop_dynamic_8));
    printf("schedule(dynamic, 16): average of %fs\n", benchmark(nb_threads, nb_runs, mandelbrot_loop_dynamic_16));
    printf("schedule(guided)     : average of %fs\n", benchmark(nb_threads, nb_runs, mandelbrot_loop_guided));
    printf("with tasks           : average of %fs\n", benchmark(nb_threads, nb_runs, mandelbrot_loop_tasks));
}

int main(int argc, char** argv)
{
    int nb_threads = argc > 1 ? atoi(argv[1]) : omp_get_max_threads();
    if (nb_threads > omp_get_max_threads()) nb_threads = omp_get_max_threads();
    int nb_runs = argc > 2 ? atoi(argv[2]) : 1; // nb iterations pour le benchmark
    
    if (nb_runs == 1) make_png(nb_threads);
    else make_benchmark(nb_threads, nb_runs);

    return EXIT_SUCCESS;
}
