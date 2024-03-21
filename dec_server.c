#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <signal.h>

// error function used for reporting issues
void error(const char *msg) {
    perror(msg);
    exit(1);
} 

// set up the socket 
int setupServerSocket(int portNumber) {
    // create the socket that will listen for connections
    int socketFD = socket(AF_INET, SOCK_STREAM, 0); 
    if(socketFD < 0)
        error("dec_server error: opening socket");

    struct sockaddr_in serverAddress;

    // clear out the address struct
    memset((char*) &serverAddress, '\0', sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;           // address should be network capable
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(portNumber);   // store the port number

    // associate the socket to the port
    if(bind(socketFD, (struct sockaddr *) &serverAddress, sizeof(serverAddress)) < 0)
        error("dec_server error: on binding\n");

    // client connection queue, support up to 5 connections
    listen(socketFD, 5);

    return socketFD;
}

void sendCode(int socketFD, char* code) {
    char buffer[256];
    char clientData[256];

    memset(buffer, '\0', sizeof(buffer));

    int status = read(socketFD, buffer, 255); 
    if(status < 0)
        error("dec_server error: reading from the socket\n");

    strcpy(clientData, buffer);
    memset(buffer, '\0', sizeof(buffer));
    strcpy(buffer, code);

    status = write(socketFD, buffer, strlen(buffer));
    if(status < 0)
        error("dec_server error: writing to the socket\n");

    if(strcmp(clientData, code)) {
        close(socketFD);
        error("dec_server error: connection rejected, code does not match\n");
    }
}

int receive(int socketFD, char str[]) {
    char buffer[256];
    int loop = 1;
    int status;

    while(loop) {
        memset(buffer, '\0', sizeof(buffer));
        status = read(socketFD, buffer, 255);
        if(status < 0) 
            error("dec_server error: reading from the socket while receiving\n");

        if(strcmp(buffer, "exit") == 0)
            loop = 0; // exit code received, end the loop
        else
            strcat(str, buffer); // print the data received
        
        memset(buffer, '\0', sizeof(buffer));
        strcpy(buffer, "ack");  // acknowledge transmission was received

        status = write(socketFD, buffer, strlen(buffer));
        if(status < 0)
                error("dec_server error: transmitting ack to the socket after receiving\n");
    }

    return 0;   // everything worked!
}

int sendPlaintext(int socketFD, char plaintext[]) {
    // create a file pointer and open the plaintext in read only mode
    FILE* fp = fmemopen(plaintext, strlen(plaintext) + 1, "r");  

    char buffer[256];
    memset(buffer, '\0', sizeof(buffer));

    int status;

    // transmit the file
    while(fgets(buffer, 255, fp)) {
        int status = write(socketFD, buffer, strlen(buffer)); // write to the socket
        if(status < 0)
            error("dec_server error: writing plaintext to the socket\n");

        memset(buffer, '\0', sizeof(buffer));

        status = read(socketFD, buffer, 255);
        if(status < 0)
            error("dec_server error: reading from the socket while writing plaintext\n");
    }

    memset(buffer, '\0', sizeof(buffer));
    strcpy(buffer, "exit");
    
    status = write(socketFD, buffer, strlen(buffer));
    if(status < 0)
        error("dec_server error: transmitting exit to the socket\n");


    memset(buffer, '\0', sizeof(buffer));
    status = read(socketFD, buffer, 255);
    if(status < 0)
        error("dec_server error: reading from the socket while transmitting\n");

    fclose(fp);

    return 0;   // everything worked!
}

int asciiToNum(char c) {
    // space
    if(c == 32) 
        return 26;

    return c - 65; // all capital letters
}

// from keygen.c
int numToAscii(int num) {
    // 'Space' is a special case
    if(num == 26)
        return 32;      // 32 = 'Space' on ASCII chart

    // numbers can be converted to letters as follows:
    return num + 65;    // 65 = 'A' on ASCII chart
}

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

    receive(clientSocketFD, ciphertext);
    // printf("SERVER: ciphertext is: %s\n", ciphertext);   // for debugging
    receive(clientSocketFD, keyfile);
    // printf("SERVER: keyfile is: %s\n", keyfile);         // for debugging
   
    // decode the plaintext using the keyfile, write to ciphertext
    decodeString(plaintext, keyfile, ciphertext);

    sendPlaintext(clientSocketFD, plaintext);

    return 0;
}

int main(int argc, char *argv[]){
    if(argc < 2)
        error("dec_server error: not enough parameters\n");

    int clientSocketFD;
    // create the socket that will listen for connections
    int socketFD = setupServerSocket(atoi(argv[1]));

    socklen_t clientLength;
    struct sockaddr_in clientAddress;
    signal(SIGCHLD, SIG_IGN);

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
            sendCode(clientSocketFD, "dec");    // send the code to dec_client (code is 'dec') 
            decrypt(clientSocketFD);            // get the files from the client and decrypt them 
            close(clientSocketFD);
            exit(0);
        }
        else
            close(clientSocketFD);              // parent process
    }

    close(socketFD);

    return 0;
}
