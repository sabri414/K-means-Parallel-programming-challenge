#include <iostream>
#include <stdio.h>
#define _USE_MATH_DEFINES
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <omp.h>
#include <string>

// setting the number of threads:
#ifndef NUMT
#define NUMT            2
#endif

// setting the number of capitals I want to try:
#ifndef NUMCAPITALS
#define NUMCAPITALS    5
#endif

// maximum iterations to allow looking for convergence:
#define MAXITERATIONS    100

// how many tries to discover the maximum performance:
#define NUMTRIES        30

#define CSV

struct city {
    std::string name;
    float longitude;
    float latitude;
    int capitalnumber;
    float mindistance;
};

#include "UsCities.data"

// setting the number of cities I want to try:
#define NUMCITIES    ( sizeof(Cities) / sizeof(struct city) )

struct capital {
    std::string name;
    float longitude;
    float latitude;
    float longsum;
    float latsum;
    int numsum;
};

struct capital Capitals[NUMCAPITALS];

float Distance(int city, int capital) {
    float dx = Cities[city].longitude - Capitals[capital].longitude;
    float dy = Cities[city].latitude - Capitals[capital].latitude;
    return sqrtf(dx * dx + dy * dy);
}

int main(int argc, char* argv[]) {
#ifdef _OPENMP
    fprintf(stderr, "OpenMP is supported -- version = %d\n", _OPENMP);
#else
    fprintf(stderr, "No OpenMP support!\n");
    return 1;
#endif

    omp_set_num_threads(NUMT);

    // seed the capitals at uniform intervals:
    for (int k = 0; k < NUMCAPITALS; k++) {
        int cityIndex = k * (NUMCITIES - 1) / (NUMCAPITALS - 1);
        Capitals[k].longitude = Cities[cityIndex].longitude;
        Capitals[k].latitude = Cities[cityIndex].latitude;
    }

    double time0, time1;
    for (int n = 0; n < MAXITERATIONS; n++) {
        // reset the summations:
        for (int k = 0; k < NUMCAPITALS; k++) {
            Capitals[k].longsum = 0.0f;
            Capitals[k].latsum = 0.0f;
            Capitals[k].numsum = 0;
        }

        time0 = omp_get_wtime();

#pragma omp parallel for schedule(static)
        for (int i = 0; i < NUMCITIES; i++) {
            int   capitalnumber = -1;
            float mindistance = 1e37f;

            for (int k = 0; k < NUMCAPITALS; k++) {
                float dist = Distance(i, k);
                if (dist < mindistance) {
                    mindistance = dist;
                    Cities[i].capitalnumber = k;
                    Cities[i].mindistance = dist;
                }
            }

            int k = Cities[i].capitalnumber;
#pragma omp critical
            {
                Capitals[k].longsum += Cities[i].longitude;
                Capitals[k].latsum += Cities[i].latitude;
                Capitals[k].numsum++;
            }
        }

        time1 = omp_get_wtime();

        // recompute centroids:
        for (int k = 0; k < NUMCAPITALS; k++) {
            Capitals[k].longitude = Capitals[k].longsum / Capitals[k].numsum;
            Capitals[k].latitude = Capitals[k].latsum / Capitals[k].numsum;
        }
    }

    double megaCityCapitalsPerSecond =
        (double)NUMCITIES * (double)NUMCAPITALS / (time1 - time0) / 1000000.0;

    // extra credit: map centroids back to nearest real city, only for 1-thread
    if (NUMT == 1) {
    for (int k = 0; k < NUMCAPITALS; k++) {
            float bestDist = 1e37f;
            int   closestCity = -1;
            for (int i = 0; i < NUMCITIES; i++) {
                float d = Distance(i, k);
                if (d < bestDist) {
                    bestDist = d;
                    closestCity = i;
                }
            }
            fprintf(stderr, "\t%3d:  %8.2f , %8.2f , %s\n",
                k,
                Capitals[k].longitude,
                Capitals[k].latitude,
                Cities[closestCity].name.c_str());
        }
    }

#ifdef CSV
    fprintf(stderr, "%2d , %4d , %4d , %8.3lf:\n",
        NUMT, NUMCITIES, NUMCAPITALS, megaCityCapitalsPerSecond);
#else
    fprintf(stderr, "%2d threads : %4d cities ; %4d capitals; megatrials/sec = %8.3lf\n",
        NUMT, NUMCITIES, NUMCAPITALS, megaCityCapitalsPerSecond);
#endif

    return 0;
}


// Run program: Ctrl + F5 or Debug > Start Without Debugging menu
// Debug program: F5 or Debug > Start Debugging menu

// Tips for Getting Started: 
//   1. Use the Solution Explorer window to add/manage files
//   2. Use the Team Explorer window to connect to source control
//   3. Use the Output window to see build output and other messages
//   4. Use the Error List window to view errors
//   5. Go to Project > Add New Item to create new code files, or Project > Add Existing Item to add existing code files to the project
//   6. In the future, to open this project again, go to File > Open > Project and select the .sln file
