#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int numToAscii(int num) {
    // 'Space' is a special case
    if(num == 26) {
        return 32;      // 32 = 'Space' on ASCII chart
    }

    // numbers can be converted to letters as follows:
    return num + 65;    // 65 = 'A' on ASCII chart
}

int main(int argc, char* argv[]) {
    // check if the user entered an argument
    if(argc > 1) {
        if(atoi(argv[1])) {
            time_t t;
            srand((unsigned) time(&t));

            for(int i = 0; i < atoi(argv[1]); i++) {
                printf("%c", numToAscii(rand() % 27));
            }

            printf("\n");

            return 0;
        }
    }

    printf("\nInvalid input\n");    // the if statement above failed, bad input

    return 1;
}
