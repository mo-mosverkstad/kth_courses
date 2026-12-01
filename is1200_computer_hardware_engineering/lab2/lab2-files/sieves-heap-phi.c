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
    // 0 is true, 1 is false. Easier since calloc zeros out for us
    uint8_t *arr = (uint8_t*)calloc(n-2, sizeof(uint8_t));
    for (size_t p = 2; p < n; p++) {
        if (arr[p-2]) continue;
        for (size_t x = 2; p*x < n; x++) {
            arr[p*x - 2] = 1; // not prime. Can be found by multiplying
        }
    }
    for (size_t i = 2; i < n; i++) {
        if (arr[i-2]) continue;
        print_number(i);
    }
    free(arr);
    printf("\n");
}

int main(int argc, char *argv[]){
    if(argc == 2)
        print_sieves(atoi(argv[1]));
    else
        printf("Please state an integer number.\n");
    return 0;
}

 
