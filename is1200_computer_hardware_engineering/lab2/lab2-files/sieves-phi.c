#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define COLUMNS 6
int counter = 0;

void print_number(int n) {
    printf("%10d ", n);
    counter++;
    if (counter == COLUMNS) {
        counter = 0;
        printf("\n");
    }
}

void print_sieves(int n) {
    uint8_t arr[n-2];
    for (size_t i = 2; i < n; i++) {
        arr[i-2] = 1; // Marked prime
    }
    for (size_t p = 2; p < n; p++) {
        if (!arr[p-2]) continue;
        for (size_t x = 2; p*x < n; x++) {
            arr[p*x - 2] = 0; // not prime. Can be found by multiplying
        }
    }
    for (size_t i = 2; i < n; i++) {
        if (!arr[i-2]) continue;
        print_number(i);
    }
    printf("\n");
}

int main(int argc, char *argv[]){
    if(argc == 2)
        print_sieves(atoi(argv[1]));
    else
        printf("Please state an integer number.\n");
    return 0;
}

 
