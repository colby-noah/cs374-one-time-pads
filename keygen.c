#include "common.h"         // custom header containing shared functions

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
