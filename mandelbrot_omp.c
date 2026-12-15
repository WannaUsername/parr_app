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
int k = 1; // parameter used for schedule dynamic and schedule static
int nb_runs = 1;
char* output_file = NULL;

int white_count = 0;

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
void mandelbrot_loop_sequential(unsigned char *img){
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
/// @brief Computes the color of every pixels in the given image using an OMP for loop that iterates over each line with the parameter schedule(static, k)
/// @param img the image's pixel color array to fill
void mandelbrot_loop_static_k(unsigned char *img){
    #pragma omp parallel for schedule(static, k) num_threads(nb_threads)
    for (int y = 0; y < height; y++)
    {
        mandelbrot_line(y, img);
    }
}
/// @brief Computes the color of every pixels in the given image using an OMP for loop that iterates over each line with the parameter schedule(dynamic, k)
/// @param img the image's pixel color array to fill
void mandelbrot_loop_dynamic_k(unsigned char *img){
    #pragma omp parallel for schedule(dynamic, k) num_threads(nb_threads)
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
/// @brief Prints a progress bar with the given progress value
/// @param progress the progress value in [0, 1]
/// @param length the length of the progress bar in number of chars
void progress_bar(double progress, int length) {
    const char *chars[] = {
        " ", "▏", "▎", "▍", "▌",
        "▋", "▊", "▉", "█"
    };

    printf("\033[K\033[97m█\033[0m[\033[32m");
    for (size_t i = 0; i < length; i++)
    {
        if (progress > 1) progress = 1;
        if (progress < 0) progress = 0;
        int index = (progress * length - i) * 8;
        if (index < 0) index = 0;
        if (index > 8) index = 8;
        printf("%s", chars[index]);
    }
    printf("\033[0m]\033[%dD", length + 3);
    fflush(stdout);
}
/// @brief Runs a benchmark of the given way to generate an image of the mandelbrot fractal set using OMP and prints the result
/// @param mandelbrot_loop the parallelization loop to use
/// @return the time it took to generate the image
double benchmark(void (*mandelbrot_loop)(unsigned char*)) {
    double temps_moyen = 0;
    for (int i = 0; i < nb_runs; i++) {
        progress_bar((double)i / nb_runs, 10);
        double temps_initial = omp_get_wtime();
        free(mandelbrot_image(mandelbrot_loop));
        temps_moyen += omp_get_wtime()-temps_initial;
    }
    printf(" average of %fs\n", temps_moyen / nb_runs);
    return temps_moyen / nb_runs;
}
/// @brief Runs a benchmark of all implemented ways to generate an image of the mandelbrot fractal set using OMP
void make_benchmark() {
    printf("Nb thread used: %d\n", nb_threads);
    printf("Nb runs used: %d\n", nb_runs);

    // printf("sequential          \t:"); benchmark(mandelbrot_loop_sequential);
    printf("schedule(static)    \t:"); benchmark(mandelbrot_loop_static);
    for (k = 1; k <=  1; k<<=1) { printf("schedule(static, %d) \t:", k); benchmark(mandelbrot_loop_static_k); }
    for (k = 1; k <= 16; k<<=1) { printf("schedule(dynamic, %d)\t:", k); benchmark(mandelbrot_loop_dynamic_k); }
    printf("schedule(guided)    \t:"); benchmark(mandelbrot_loop_guided);
    printf("with tasks          \t:"); benchmark(mandelbrot_loop_tasks);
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
