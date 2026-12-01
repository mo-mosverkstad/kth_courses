#include <stdio.h>
#include <stdlib.h>

#define COLUMNS 6

int counter = 0;

void print_number(int n)
{
    printf("%10d ", n);
    counter++;

    if (counter == COLUMNS) {
        printf("\n");
        counter = 0;
    }
}

void print_sieves(int n){
    // mark or no mark, the number is translated as i+2 for index i
    char *numbers = (char *) malloc((n-1) * sizeof(char));
    for (int i = 0; i < n-1; i++) numbers[i] = 0; // initialize the array with no marks
    for (int p = 2; p <= n; p++){
        if (numbers[p-2] == 0){ // p is still considered prime
            int multiple = p << 1;
            while (multiple <= n){
                numbers[multiple-2] = 1;
                multiple += p;
            }
        }
    }
    for (int i = 0; i < n-1; i++){
        if (numbers[i] == 0) print_number(i + 2);
    }
    free(numbers);
}


// 'argc' contains the number of program arguments, and
// 'argv' is an array of char pointers, where each
// char pointer points to a null-terminated string.
int main(int argc, char *argv[]){
    if(argc == 2){
        print_sieves(atoi(argv[1]));
    }
    else
        printf("Please state an integer number.\n");
    return 0;
}