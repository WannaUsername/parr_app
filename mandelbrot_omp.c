#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <sys/time.h>
#include <math.h>
#include <unistd.h>

// gcc -fopenmp -o mandelbrot_omp.out mandelbrot_omp.c -lm

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define NB_CHANNELS 3

#include "lib_stb_image/stb_image_write.h"
#include "mandelbrot_math.c"
int width  = 2000;
int height = 2000;
int nb_threads = 1;
int nb_runs = 1;
char* output_file = NULL;

/// @brief Computes the color of a pixel based on its coordinates
/// @param x the x coordinate of the pixel in the final image
/// @param y the y coordinate of the pixel in the final image
/// @param img the image's pixel color array to fill
void mandelbrot_pixel(int x, int y, unsigned char *img){
    // computes the index of the pixel in the image
    int pixelIndex = (y * width + x) * NB_CHANNELS;

    mandelbrot_color(
        mandelbrot_point(
            remap(x, 0, width, x_min, x_max),
            remap(y, height, 0, y_min, y_max)),
        img + pixelIndex
    );
}
/// @brief Computes the color of a line of pixels based on its y coordinates
/// @param y the y coordinate of the line of pixels in the final image
/// @param img the image's pixel color array to fill
void mandelbrot_line(int y, unsigned char *img){
    for (int x = 0; x < width; x++)
    {
        mandelbrot_pixel(x, y, img);
    }
}

/// @brief Computes the color of every pixels in the given image without any parallelization
/// @param img the image's pixel color array to fill
void mandelbrot_loop_unparallelized(unsigned char *img){
    for (int y = 0; y < height; y++)
    {
        #pragma omp task
        {
            mandelbrot_line(y, img);
        }
    }
}
/// @brief Computes the color of every pixels in the given image using an OMP tast for each line
/// @param img the image's pixel color array to fill
void mandelbrot_loop_tasks(unsigned char *img){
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
/// @brief Computes the color of every pixels in the given image using an OMP for loop that iterates over each line with the parameter schedule(static)
/// @param img the image's pixel color array to fill
void mandelbrot_loop_static(unsigned char *img){
    #pragma omp parallel for schedule(static) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
/// @brief Computes the color of every pixels in the given image using an OMP for loop that iterates over each line with the parameter schedule(static, 1)
/// @param img the image's pixel color array to fill
void mandelbrot_loop_static_1(unsigned char *img){
    #pragma omp parallel for schedule(static, 1) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
/// @brief Computes the color of every pixels in the given image using an OMP for loop that iterates over each line with the parameter schedule(dynamic, 1)
/// @param img the image's pixel color array to fill
void mandelbrot_loop_dynamic_1(unsigned char *img){
    #pragma omp parallel for schedule(dynamic, 1) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
/// @brief Computes the color of every pixels in the given image using an OMP for loop that iterates over each line with the parameter schedule(dynamic, 2)
/// @param img the image's pixel color array to fill
void mandelbrot_loop_dynamic_2(unsigned char *img){
    #pragma omp parallel for schedule(dynamic, 2) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
/// @brief Computes the color of every pixels in the given image using an OMP for loop that iterates over each line with the parameter schedule(dynamic, 4)
/// @param img the image's pixel color array to fill
void mandelbrot_loop_dynamic_4(unsigned char *img){
    #pragma omp parallel for schedule(dynamic, 4) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
/// @brief Computes the color of every pixels in the given image using an OMP for loop that iterates over each line with the parameter schedule(dynamic, 8)
/// @param img the image's pixel color array to fill
void mandelbrot_loop_dynamic_8(unsigned char *img){
    #pragma omp parallel for schedule(dynamic, 8) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
/// @brief Computes the color of every pixels in the given image using an OMP for loop that iterates over each line with the parameter schedule(dynamic, 16)
/// @param img the image's pixel color array to fill
void mandelbrot_loop_dynamic_16(unsigned char *img){
    #pragma omp parallel for schedule(dynamic, 16) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
/// @brief Computes the color of every pixels in the given image using an OMP for loop that iterates over each line with the parameter schedule(guided)
/// @param img the image's pixel color array to fill
void mandelbrot_loop_guided(unsigned char *img){
    #pragma omp parallel for schedule(guided) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}

/// @brief Creates the pixel array of the image using a given parallelization method
/// @param mandelbrot_loop the parallelization loop to use
/// @return the pixel array created
unsigned char* mandelbrot_image(void (*mandelbrot_loop)(unsigned char*)){
    // Buffer de pixels : 3 octets (R, G, B) par pixel.
    unsigned char *img = (unsigned char *)malloc(width * height * NB_CHANNELS);
    if (img == NULL)
    {
        printf("Allocation failed\n");
        exit(EXIT_FAILURE);
    }

    mandelbrot_loop(img);

    return img;
}

/// @brief Creates and saves an image of the mandelbrot fractal set
void make_png() {
    printf("Nb thread used: %d\n", nb_threads);

    double temps_initial = omp_get_wtime();
    unsigned char *img = mandelbrot_image(mandelbrot_loop_tasks);
    
    printf("Image generated in %fs\n", omp_get_wtime()-temps_initial);
    // Écriture du PNG.
    // Arguments : chemin, largeur, hauteur, nb de canaux, données, taille d'une ligne en octets (stride).
    int ok = stbi_write_png(output_file ? output_file : "mandelbrot.png", width, height, NB_CHANNELS, img, width * NB_CHANNELS);
    if (!ok)
    {
        printf("Cannot write image\n");
        free(img);
        exit(EXIT_FAILURE);
    }
    
    printf("Image generated and written in %fs\n", omp_get_wtime()-temps_initial);
    printf("Image written: %s (%dx%d)\n", output_file ? output_file : "mandelbrot.png", width, height);
    free(img);
}
/// @brief Creates an image of the mandelbrot fractal set using the given method and returns the time it took to do so
/// @param nb_runs the number of runs to average for each method
/// @param mandelbrot_loop the parallelization loop to use
/// @return the time it took to generate the image
double benchmark(void (*mandelbrot_loop)(unsigned char*)) {
    double temps_moyen = 0;
    for (int i = 0; i < nb_runs; i++) {
        double temps_initial = omp_get_wtime();
        free(mandelbrot_image(mandelbrot_loop));
        temps_moyen += omp_get_wtime()-temps_initial;
    }
    return temps_moyen / nb_runs;
}
/// @brief Runs a benchmark of all implemented ways to generate an image of the mandelbrot fractal set using OMP
/// @param nb_runs the number of runs to average for each method
void make_benchmark() {
    printf("Nb thread used: %d\n", nb_threads);
    printf("Nb runs used: %d\n", nb_runs);

    printf("schedule(static)     : average of %fs\n", benchmark(mandelbrot_loop_static));
    printf("schedule(static, 1)  : average of %fs\n", benchmark(mandelbrot_loop_static_1));
    printf("schedule(dynamic, 1) : average of %fs\n", benchmark(mandelbrot_loop_dynamic_1));
    printf("schedule(dynamic, 2) : average of %fs\n", benchmark(mandelbrot_loop_dynamic_2));
    printf("schedule(dynamic, 4) : average of %fs\n", benchmark(mandelbrot_loop_dynamic_4));
    printf("schedule(dynamic, 8) : average of %fs\n", benchmark(mandelbrot_loop_dynamic_8));
    printf("schedule(dynamic, 16): average of %fs\n", benchmark(mandelbrot_loop_dynamic_16));
    printf("schedule(guided)     : average of %fs\n", benchmark(mandelbrot_loop_guided));
    printf("with tasks           : average of %fs\n", benchmark(mandelbrot_loop_tasks));
}

void readParameters(int argc, char** argv) {
    char opt;
    while ((opt = getopt(argc, argv, "o:t:w:b:hl:r:u:d:")) != -1) {
        switch (opt) {
            case 'o':
                output_file = optarg;
                break;
            case 't':
                nb_threads = atoi(optarg);
                if (nb_threads > omp_get_max_threads()) nb_threads = omp_get_max_threads();
                break;
            case 'w':
                width = atoi(optarg);
                height = width;
                break;
            case 'b':
                nb_runs = atoi(optarg);
                break;
            case 'l':
                x_min = atof(optarg);
                break;
            case 'r':
                x_max = atof(optarg);
                break;
            case 'd':
                y_min = atof(optarg);
                break;
            case 'u':
                y_max = atof(optarg);
                break;
            case 'h':
                fprintf(stderr, "Usage: %s [-o <output_image>] [-w <image_width>]\n\t[-t <nb_threads>] [-b <nb_runs>]\n\t[-l/r/u/d <left/right/up/down_coord>]\n\t", argv[0]);
                exit(0);
            case '?':
                fprintf(stderr, "Usage: %s [-o <output_image>] [-w <image_width>]\n\t[-t <nb_threads>] [-b <nb_runs>]\n\t[-l/r/u/d <left/right/up/down_coord>]\n\t", argv[0]);
                exit(EXIT_FAILURE);
            default:
                abort();
        }
    }
}
int main(int argc, char** argv)
{
    nb_threads = omp_get_max_threads();
    readParameters(argc, argv);
    
    if (nb_runs == 1) make_png();
    else make_benchmark();

    return EXIT_SUCCESS;
}
