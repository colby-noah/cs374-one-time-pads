#include "common.h"         // custom header containing shared functions

// encodes individual characters given the plaintext letter and a key
char encodeChar(char letter, char key) {
    // (plaintext alphabet position + key alphabet position) % 27, converted to ascii for the ciphertext
    return numToAscii((asciiToNum(letter) + asciiToNum(key)) % 27);
}

// encodes an entire string given a plaintext, keyfile, and a ciphertext to write to
void encodeString(char plaintext[], char keyfile[], char ciphertext[]) {
    int i = -1;
    do {
        i++; 
        if(plaintext[i] != '\0' && plaintext[i] != '\n')
            ciphertext[i] = encodeChar(plaintext[i], keyfile[i]);
        else
            ciphertext[i] = '\0'; // at the end of the plaintext, add on the null terminator
    
    }while(plaintext[i] != '\0'); // while the plaintext's current char is not the null terminator
}

int encrypt(int clientSocketFD) {
    char plaintext[999999];
    char keyfile[999999];
    char ciphertext[999999];

    receive(clientSocketFD, plaintext, "enc_server");
    // printf("SERVER: plaintext is: %s\n", plaintext);     // for debugging
    receive(clientSocketFD, keyfile, "enc_server");
    // printf("SERVER: keyfile is: %s\n", keyfile);         // for debugging
   
    // encode the plaintext using the keyfile, write to ciphertext
    encodeString(plaintext, keyfile, ciphertext);

    FILE* ctxtFP = fmemopen(ciphertext, strlen(ciphertext), "r");
    if(ctxtFP == NULL)
        error("enc_server error: creating ciphertext file pointer\n");

    transmitFile(clientSocketFD, ctxtFP, "enc_server");

    return 0;
}

int main(int argc, char *argv[]){
    if(argc < 2)
        error("enc_server error: not enough parameters\n");

    int clientSocketFD;
    // create the socket that will listen for connections
    int socketFD = setupServerSocket(atoi(argv[1]), "enc_server");

    socklen_t clientLength;
    struct sockaddr_in clientAddress;
    signal(SIGCHLD, SIG_IGN);   // setup a signal handler to ignore when a child process terminates

    while(1) {
        clientLength = sizeof(clientAddress);
        clientSocketFD = accept(socketFD, (struct sockaddr *) &clientAddress, &clientLength);
        if(clientSocketFD < 0)
            error("enc_server error: on accept\n");


        printf("enc_server: Connected to client running at host %d port %d\n", 
                                                    ntohs(clientAddress.sin_addr.s_addr),
                                                    ntohs(clientAddress.sin_port));

        if(fork() == 0) {
            // child process
            sendCode(clientSocketFD, "enc", "enc_server");      // send the code to enc_client (code is 'enc') 
            encrypt(clientSocketFD);                            // get the files from the client and encrypt them 
            close(clientSocketFD);
            exit(0);
        }
        else
            close(clientSocketFD);  // parent process
    }

    close(socketFD);

    return 0;
}
