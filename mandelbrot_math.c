#include <math.h>

#define RED 0
#define GREEN 1
#define BLUE 2

#define COLOR_TRANSITION_0 1
#define COLOR_0_R 0
#define COLOR_0_G 0
#define COLOR_0_B 0
#define COLOR_TRANSITION_1 10
#define COLOR_1_R 110
#define COLOR_1_G 241
#define COLOR_1_B 149
#define COLOR_TRANSITION_2 40
#define COLOR_2_R 248
#define COLOR_2_G 150
#define COLOR_2_B 30
#define COLOR_TRANSITION_3 200
#define COLOR_3_R 249
#define COLOR_3_G 3
#define COLOR_3_B 94
#define COLOR_TRANSITION_4 500
#define COLOR_4_R 59
#define COLOR_4_G 235
#define COLOR_4_B 213

int Nmax = 1000;
double x_max = 0.5;
double x_min = -2;
double y_max = 1.25;
double y_min = -1.25;

/// @brief Computes the linear interpolation of a and b with the factor t
/// @param a the first value (t = 0)
/// @param b the last value  (t = 1)
/// @param t the factor in [0, 1]
/// @return the result of the interpolation
double lerp(double a, double b, double t) {
    return a * (1 - t) + b * t;
}
/// @brief Calculates the linear parameter t that produces the interpolant v within the range [a, b].
/// @param a the start value
/// @param b the end value
/// @param v the value in [a, b]
/// @return the result of the inverse lerp
double inverseLerp(double a, double b, double v) {
    return (v - a) / (b - a);
}
/// @brief Computes the bezier interpolation of a and b with the factor t
/// @param a the first value (t = 0)
/// @param b the handle point
/// @param c the last value  (t = 1)
/// @param t the factor in [0, 1]
/// @return the result of the interpolation
double bezier(double a, double b, double c, double t) {
    lerp(lerp(a, b, t), lerp(b, c, t), t);
}

/// @brief Remaps the input value from the range [input_min, input_max] to the range [output_min, output_max]
/// @param value the value to remap
/// @param input_min the start value of the input interval
/// @param input_max the end value of the input interval
/// @param output_min the start value of the output interval
/// @param output_max the end value of the output interval
/// @return the result of the remapping
double remap(double value, double input_min, double input_max, double output_min, double output_max) {
    return lerp(output_min, output_max, inverseLerp(input_min, input_max, value));
}
/// @brief Remaps the input value in [0, 1]
/// @param v the value to remap
/// @param k the factor (0 = linear, > = middle values are higher, < = middle values are lower)
/// @return the result of the remapping
double toneMap(double v, double k) {
    return (k + 1.0) * v / (1.0 + k * v);
}
/// @brief Remaps the input value in [0, 1]
/// @param v the value to remap
/// @param a the factor (near 0 = linear, > = middle values are higher)
/// @return the result of the remapping
/// @note this operation does the inverse of (e^(a*v)-1) / (e^a-1)
double expMap(double v, double a) {
    return log(v*(exp(a)-1)+1) / a;
}
/// @brief Remaps the input value in [0, 1]
/// @param v the value to remap
/// @return the result of the remapping
double smoothstep(double v) {
    return v*v*(3 - 2*v);
}

/// @brief Computes the color of a point based on its iteration count on the mandelbrot set
/// @param color the color components to set
void mandelbrot_color(int iter, unsigned char *color){
    if (iter == Nmax){ // points inside the fractal are white
        color[RED]   = 255;
        color[GREEN] = 255;
        color[BLUE]  = 255;
    }
    else{ // points outside the fractal get a color based on the number of iterations
        if (iter < COLOR_TRANSITION_0) {
            color[RED]   = (unsigned char)(COLOR_0_R);
            color[GREEN] = (unsigned char)(COLOR_0_G);
            color[BLUE]  = (unsigned char)(COLOR_0_B);
        }
        else if (iter < COLOR_TRANSITION_1) {
            double t = inverseLerp(COLOR_TRANSITION_0, COLOR_TRANSITION_1, iter);
            color[RED]   = (unsigned char)(lerp(COLOR_0_R, COLOR_1_R, t));
            color[GREEN] = (unsigned char)(lerp(COLOR_0_G, COLOR_1_G, t));
            color[BLUE]  = (unsigned char)(lerp(COLOR_0_B, COLOR_1_B, t));
        }
        else if (iter < COLOR_TRANSITION_2) {
            double t = inverseLerp(COLOR_TRANSITION_1, COLOR_TRANSITION_2, iter);
            color[RED]   = (unsigned char)(lerp(COLOR_1_R, COLOR_2_R, t));
            color[GREEN] = (unsigned char)(lerp(COLOR_1_G, COLOR_2_G, t));
            color[BLUE]  = (unsigned char)(lerp(COLOR_1_B, COLOR_2_B, t));
        }
        else if (iter < COLOR_TRANSITION_3) {
            double t = inverseLerp(COLOR_TRANSITION_2, COLOR_TRANSITION_3, iter);
            color[RED]   = (unsigned char)(lerp(COLOR_2_R, COLOR_3_R, t));
            color[GREEN] = (unsigned char)(lerp(COLOR_2_G, COLOR_3_G, t));
            color[BLUE]  = (unsigned char)(lerp(COLOR_2_B, COLOR_3_B, t));
        }
        else if (iter < COLOR_TRANSITION_4) {
            double t = inverseLerp(COLOR_TRANSITION_3, COLOR_TRANSITION_4, iter);
            color[RED]   = (unsigned char)(lerp(COLOR_3_R, COLOR_4_R, t));
            color[GREEN] = (unsigned char)(lerp(COLOR_3_G, COLOR_4_G, t));
            color[BLUE]  = (unsigned char)(lerp(COLOR_3_B, COLOR_4_B, t));
        }
        else if (iter >= COLOR_TRANSITION_4) {
            color[RED]   = (unsigned char)(COLOR_4_R);
            color[GREEN] = (unsigned char)(COLOR_4_G);
            color[BLUE]  = (unsigned char)(COLOR_4_B);
        }
    }
}

/// @brief Computes the number of iterations before the given point escapes the unit circle
/// @param x the x coordinate of the point in the space
/// @param y the y coordinate of the point in the space
int mandelbrot_point(double x, double y){
    int n = 0;
    double a = 0.0;
    double b = 0.0;
    while (n < Nmax && a*a + b*b <= 4.0) { /* tant que c ne s’est pas échappé */
        double newt_a = a*a - b*b + x;
        b = 2.0*a*b + y;
        a = newt_a;
        n++;
    }
    return n;
}