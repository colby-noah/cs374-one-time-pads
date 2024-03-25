#include "common.h"         // custom header containing shared functions 

int main(int argc, char *argv[]) {
    // check for correct number of parameters
    if(argc < 3)
        error("dec_client error: not enough parameters\n");
    
    FILE *ciphertextFP, *keyfileFP;  // file pointers

    // attempt to open both files in read only mode
    ciphertextFP = fopen(argv[1], "r");
    keyfileFP = fopen(argv[2], "r");

    if(ciphertextFP == NULL)
        error("dec_client error: opening the ciphertext file\n");
    if(keyfileFP == NULL)
        error("dec_client error: opening the key file\n");

    // check if the ciphertext is larger than the key file
    if(fileSize(ciphertextFP) >= fileSize(keyfileFP)) {
        fprintf(stderr, "dec_client error: key '%s' is too short\n", argv[2]);
        exit(1);
    }

    // check both files for invalid characters (function will return 1)
    if(hasBadChar(ciphertextFP, "dec_client"))
        error("dec_client error: invalid character in ciphertext\n");
    if(hasBadChar(keyfileFP, "dec_client"))
        error("dec_client error: invalid character in key file\n");

    // setup and connect to the socket
    int socketFD = setupClientSocket(atoi(argv[3]), "dec_client");

    // listen for code from dec_server, exits if code does not match
    connectServer(socketFD, "dec", "dec_client");

    transmit(socketFD, ciphertextFP, "dec_client");
    transmit(socketFD, keyfileFP, "dec_client");

    fclose(ciphertextFP);
    fclose(keyfileFP);

    char plaintext[999999];
    receive(socketFD, plaintext, "dec_client");

    // Close the socket
    close(socketFD); 

    printf("%s\n", plaintext);

    return 0;
}
