#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <sys/time.h>
#include <math.h>
#include <stdbool.h>
#include <mpi.h>


#define STB_IMAGE_WRITE_IMPLEMENTATION
#define CHANNEL_BIG_DATA 1
#define CHANNEL_SMALL_CHECK 0
#define CHANNEL_AVAILBILITY 2
#define MASTER_CORE 1
#define WRITER_CORE 0
#include "lib_stb_image/stb_image_write.h"
const int width  = 2000;
const int height = 2000;
const int nbChannels = 3; // RGB
const int Nmax = 1000;
const double x_max = 0.5;
const double x_min = -2;
const double y_max = 1.25;
const double y_min = -1.25;


// worker utility
void mandelbrot(int x, int y, unsigned char *img, int indice){

    
    double a = x_min+(double)x*((x_max-x_min)/height);
    double b = y_min+(double)y*((y_max-y_min)/width);
    
    int n = 0;
    double x_ = 0.0;
    double y_ = 0.0;
    while (n < Nmax && x_*x_ + y_*y_ <= 4.0) { /* tant que c ne s’est pas echappe */
        double xt = x_*x_ - y_*y_ + a;
        y_ = 2.0*x_*y_ + b;
        x_ = xt;
        n++;
    }
    
    if (n == Nmax){
        img[indice + 0] = (unsigned char)(255);            // R : degrade horizontal
        img[indice + 1] = (unsigned char)(255);           // G : degrade vertical
        img[indice + 2] = (unsigned char)(255);          // B : degrade horizontal inverse 
    
    }
    else{
        double t = sqrt((double)n/Nmax);
        double R = 255 * 9 * (1 - t) * t*t*t;
        double G= 255 * 15 * (1 - t)* (1-t) * t*t;
        double B = 255 * 8.5 * (1 - t)* (1-t)* (1-t) *t;
        img[indice + 0] = (unsigned char)(R);            // R : degrade horizontal
        img[indice + 1] = (unsigned char)(G);           // G : degrade vertical
        img[indice + 2] = (unsigned char)(B);          // B : degrade horizontal inverse
    }
}

void mandel_line(int y, unsigned char *img){
    //#pragma omp parallel for
    for (int x = 0; x < width; x++)
        {
            int pixelIndex =  x * nbChannels;
            mandelbrot(x, y, img, pixelIndex);
                   
        }
}

void mandel_chunk(int* data_to_treat, unsigned char *img){
    #pragma omp parallel for
    for (int i=0; i<sizeof(data_to_treat)/sizeof(data_to_treat[0]); i+=2){
        int x = data_to_treat[i];
        int y = data_to_treat[i+1];
        mandelbrot(x, y, img, i);
    }
}
// end of worker utility


// master utility
bool send_data(int worker, int data_position, int* in_data){
    int data_size =  sizeof(in_data)/sizeof(in_data[0])/2;
    MPI_Send(&data_size, 1, MPI_INT, worker, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD);
    MPI_Send(&data_position, 1, MPI_INT, worker, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD);

    bool recieved=false;
    MPI_Recv(&recieved, 1, MPI_C_BOOL, worker, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (!recieved)return false;

    MPI_Send(in_data, sizeof(in_data)/sizeof(in_data[0]), MPI_INT, worker, CHANNEL_BIG_DATA, MPI_COMM_WORLD);
    return true;
}

bool  receive_data(int worker, unsigned char * img_total){
    bool received=true;

    int data_size=0;
    MPI_Recv(&data_size, 1, MPI_INT, worker, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    received = data_size>0;
    MPI_Send(&received, 1, MPI_INT, worker, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD);
    if (!received)return false;

    unsigned char *img = (unsigned char *)malloc(data_size);

    MPI_Recv(img, sizeof(img)/sizeof(img[0]), MPI_UNSIGNED_CHAR, worker, CHANNEL_BIG_DATA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    int data_pos=0;
    MPI_Recv(&data_size, 1, MPI_INT, worker, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    data_pos = data_pos*width*3;
    memcpy(&img_total[data_pos], img, data_size*sizeof(unsigned char));
    return true;
}

int* prep_data(int nb_sent){
    int * data_chun = (int *)malloc(2*width);
    for (int i=0; i<width*2; i+=2) {data_chun[i]=nb_sent; data_chun[i+1]=i; }
    return data_chun;
}
// end of master utility

// main core
void master_core(int nb_core_total){

    bool const_true = true;
    bool const_false = false;
    int nb_transaction = 0;
    int nb_transaction_finished = 0;

    unsigned char *img_total = (unsigned char *)malloc(width * height * nbChannels);
    while(1){
        int worker_dispo=0;
        MPI_Recv(&worker_dispo, 1, MPI_INT, MPI_ANY_SOURCE, CHANNEL_AVAILBILITY,MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        if (worker_dispo<=1)continue;
        MPI_Send(&const_true, 1, MPI_C_BOOL, worker_dispo, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD);
        int worker_state = 0;
        MPI_Recv(&worker_state, 1, MPI_INT, worker_dispo, CHANNEL_SMALL_CHECK,MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        switch (worker_state){
            case 1:
                int* data_chunk = prep_data(nb_transaction);
                send_data(worker_dispo, nb_transaction, data_chunk);
                nb_transaction++;
                break;
            case 2:
                receive_data(worker_dispo,img_total);
                nb_transaction_finished++;
                break;
        }

    }


}

void writer_core(){
   
}

void worker_core(int work_id){

    int data_size=0;
    bool recieved=false;
    while (data_size>=0){

        //init the discusion
        int dispo=1;
        MPI_Send(&work_id, 1, MPI_INT, 1, CHANNEL_AVAILBILITY, MPI_COMM_WORLD);
        MPI_Recv(&recieved, 1, MPI_C_BOOL, 1, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        if (!recieved)continue;
        MPI_Send(&dispo, 1, MPI_INT, 1, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD);


        // begin send data from master
        data_size=0;
        MPI_Recv(&data_size, 1, MPI_INT, 1, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        int data_pos = 0;
        MPI_Recv(&data_pos, 1, MPI_INT, 1, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        recieved = data_size>0;
        MPI_Send(&recieved, 1, MPI_C_BOOL, 1, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD);
        if (!recieved)continue;

        int* data_to_treat = (int *)malloc(2*data_size);
        MPI_Recv(data_to_treat, 2*data_size, MPI_INT, 1, CHANNEL_BIG_DATA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        // end send data
        data_size = data_size/2 * 1 * nbChannels;
        unsigned char *img = (unsigned char *)malloc(data_size);
        mandel_chunk(data_to_treat, img);

        // reopen discusion
        dispo=2;
        MPI_Send(&work_id, 1, MPI_INT, 1, CHANNEL_AVAILBILITY, MPI_COMM_WORLD);
        MPI_Recv(&recieved, 1, MPI_C_BOOL, 1, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        if (!recieved)continue;
        MPI_Send(&dispo, 1, MPI_INT, 1, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD);

        // begin recieve data


        MPI_Send(&data_size, 1, MPI_INT, 1, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD);
        MPI_Recv(&recieved, 1, MPI_C_BOOL, 1, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        if(recieved){
            MPI_Send(img, data_size, MPI_UNSIGNED_CHAR, 1, CHANNEL_BIG_DATA, MPI_COMM_WORLD);
            MPI_Send(&data_pos, 1, MPI_INT, 1, CHANNEL_SMALL_CHECK, MPI_COMM_WORLD);
        }


    }
}
/*
{
    double temp_initial = omp_get_wtime();

    // Buffer de pixels : 3 octets (R, G, B) par pixel.
    unsigned char *img = (unsigned char *)malloc(width * height * nbChannels);
    if (img == NULL)
    {
        printf("Allocation failed\n");
        return EXIT_FAILURE;
    }
    
    // Remplissage : la couleur dpend de la position (x, y).
    #pragma omp parallel for
    for (int y = 0; y < height; y++)
    {
        #pragma omp task
        {
            mandel_line(y, img);
        }
    }
    printf("we did it, just need to save, timestamp:%f", omp_get_wtime()-temp_initial);
    // criture du PNG.
    // Arguments : chemin, largeur, hauteur, nb de canaux, donnes, taille d'une ligne en octets (stride).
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
*/
int main(void)
{
    // init
    MPI_Init(NULL, NULL);
    
    // get info on world
    int world_size;
    MPI_Comm_size(MPI_COMM_WORLD, &world_size);
    
    char processor_name[MPI_MAX_PROCESSOR_NAME];
    int name_len;
    MPI_Get_processor_name(processor_name, &name_len);

    int world_rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
    
    if (world_size<3){
        fprintf(stderr, "World size must be three for this parralelisation\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }


    // launch work
    switch (world_rank){
        case 0:
            writer_core();
            break;
        case 1:
            master_core(world_size);
            break;
        default:
            worker_core(world_rank);
    }


    MPI_Finalize();
}















