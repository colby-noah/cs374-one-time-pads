#include "common.h"         // custom header containing shared functions

// decodes individual characters given the cipher and a key
char decodeChar(char cipher, char key) {
    char letter;
    // negative number, add 27
    if((asciiToNum(cipher) - asciiToNum(key)) < 0)
        letter = numToAscii(27 + (asciiToNum(cipher) - asciiToNum(key)));
    else
        letter = numToAscii((asciiToNum(cipher) - asciiToNum(key)) % 27);

    return letter;
}

// decodes an entire string given a ciphertext, keyfile, and a plaintext to write to
void decodeString(char plaintext[], char keyfile[], char ciphertext[]) {
    int i = -1;
    do {
        i++; 
        if(ciphertext[i] != '\0' && ciphertext[i] != '\n')
            plaintext[i] = decodeChar(ciphertext[i], keyfile[i]);
        else
            plaintext[i] = '\0'; // at the end of the ciphertext, add on the null terminator
    
    }while(ciphertext[i] != '\0'); // while the ciphertext's current char is not the null terminator
}

int decrypt(int clientSocketFD) {
    char plaintext[999999];
    char keyfile[999999];
    char ciphertext[999999];

    receive(clientSocketFD, ciphertext, "dec_server");
    // printf("SERVER: ciphertext is: %s\n", ciphertext);   // for debugging
    receive(clientSocketFD, keyfile, "dec_server");
    // printf("SERVER: keyfile is: %s\n", keyfile);         // for debugging
   
    // decode the plaintext using the keyfile, write to ciphertext
    decodeString(plaintext, keyfile, ciphertext);

    FILE* ptxtFP = fmemopen(plaintext, strlen(ciphertext), "r");
    if(ptxtFP == NULL)
        error("dec_server error: creating plaintext file pointer\n");

    transmitFile(clientSocketFD, ptxtFP, "dec_server");

    return 0;
}

int main(int argc, char *argv[]){
    if(argc < 2)
        error("dec_server error: not enough parameters\n");

    int clientSocketFD;
    // create the socket that will listen for connections
    int socketFD = setupServerSocket(atoi(argv[1]), "dec_server");

    socklen_t clientLength;
    struct sockaddr_in clientAddress;
    signal(SIGCHLD, SIG_IGN);   // setup a signal handler to ignore when a child process terminates

    while(1) {
        clientLength = sizeof(clientAddress);
        clientSocketFD = accept(socketFD, (struct sockaddr *) &clientAddress, &clientLength);
        if(clientSocketFD < 0)
            error("dec_server error: on accept\n");

        printf("dec_server: Connected to client running at host %d port %d\n", 
                                                    ntohs(clientAddress.sin_addr.s_addr),
                                                    ntohs(clientAddress.sin_port));

        if(fork() == 0) {
            // child process
            sendCode(clientSocketFD, "dec", "dec_server");      // send the code to dec_client (code is 'dec') 
            decrypt(clientSocketFD);                            // get the files from the client and decrypt them 
            close(clientSocketFD);
            exit(0);
        }
        else
            close(clientSocketFD);  // parent process
    }

    close(socketFD);

    return 0;
}
