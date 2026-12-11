#include <stdio.h>
#include <stdlib.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "lib_stb_image/stb_image_write.h"

int main(void)
{
    const int width  = 512;
    const int height = 512;
    const int nbChannels = 3; // RGB

    // Buffer de pixels : 3 octets (R, G, B) par pixel.
    unsigned char *img = (unsigned char *)malloc(width * height * nbChannels);
    if (img == NULL)
    {
        printf("Allocation failed\n");
        return EXIT_FAILURE;
    }

    // Remplissage : la couleur dépend de la position (x, y).
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            int idx = (y * width + x) * nbChannels;

            img[idx + 0] = (unsigned char)(x * 255 / (width - 1));            // R : dégradé horizontal
            img[idx + 1] = (unsigned char)(y * 255 / (height - 1));           // G : dégradé vertical
            img[idx + 2] = (unsigned char)(255 - x * 255 / (width - 1));      // B : dégradé horizontal inversé
        }
    }

    // Écriture du PNG.
    // Arguments : chemin, largeur, hauteur, nb de canaux, données, taille d'une ligne en octets (stride).
    int ok = stbi_write_png("gradient.png", width, height, nbChannels, img, width * nbChannels);
    if (!ok)
    {
        printf("Cannot write image\n");
        free(img);
        return EXIT_FAILURE;
    }

    printf("Image written: gradient.png (%dx%d)\n", width, height);

    free(img);
    return EXIT_SUCCESS;
}