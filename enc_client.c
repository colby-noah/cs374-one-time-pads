#include "common.h"         // custom header containing shared functions

int main(int argc, char *argv[]) {
    // check for correct number of parameters
    if(argc < 3)
        error("enc_client error: not enough parameters\n");
    
    FILE *plaintextFP, *keyfileFP;  // file pointers

    // attempt to open both files in read only mode
    plaintextFP = fopen(argv[1], "r");
    keyfileFP = fopen(argv[2], "r");

    if(plaintextFP == NULL)
        error("enc_client error: opening the plaintext file\n");
    if(keyfileFP == NULL)
        error("enc_client error: opening the key file\n");

    // check if the plaintext is larger than the key file
    if(fileSize(plaintextFP) >= fileSize(keyfileFP)) {
        fprintf(stderr, "enc_client error: key '%s' is too short\n", argv[2]);
        exit(1);
    }

    // check both files for invalid characters (function will return 1)
    if(hasBadChar(plaintextFP, "enc_client")) {
        fprintf(stderr, "enc_client error: invalid character in %s\n", argv[1]);
        exit(1);
    }
    if(hasBadChar(keyfileFP, "enc_client")) {
        fprintf(stderr, "enc_client error: invalid character in %s\n", argv[2]);
        exit(1);
    }

    // setup and connect to the socket
    int socketFD = setupClientSocket(atoi(argv[3]), "enc_client");

    // listen for code from enc_server, exits if code does not match
    connectServer(socketFD, "enc", "enc_client");

    transmitFile(socketFD, plaintextFP, "enc_client");
    transmitFile(socketFD, keyfileFP, "enc_client");

    fclose(plaintextFP);
    fclose(keyfileFP);

    char ciphertext[999999];
    receive(socketFD, ciphertext, "enc_client");

    // Close the socket
    close(socketFD); 

    printf("%s\n", ciphertext);

    return 0;
}
