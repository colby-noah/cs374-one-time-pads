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
        error("enc_server error: opening socket");

    struct sockaddr_in serverAddress;

    // clear out the address struct
    memset((char*) &serverAddress, '\0', sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;           // address should be network capable
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(portNumber);   // store the port number

    // associate the socket to the port
    if(bind(socketFD, (struct sockaddr *) &serverAddress, sizeof(serverAddress)) < 0)
        error("enc_server error: on binding\n");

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
        error("enc_server error: reading from the socket\n");

    strcpy(clientData, buffer);
    memset(buffer, '\0', sizeof(buffer));
    strcpy(buffer, code);

    status = write(socketFD, buffer, strlen(buffer));
    if(status < 0)
        error("enc_server error: writing to the socket\n");

    if(strcmp(clientData, code)) {
        close(socketFD);
        error("enc_server error: connection rejected, code does not match\n");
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
            error("enc_server error: reading from the socket while receiving\n");

        if(strcmp(buffer, "exit") == 0)
            loop = 0; // exit code received, end the loop
        else
            strcat(str, buffer); // print the data received
        
        memset(buffer, '\0', sizeof(buffer));
        strcpy(buffer, "ack");  // acknowledge transmission was received

        status = write(socketFD, buffer, strlen(buffer));
        if(status < 0)
                error("enc_server error: transmitting ack to the socket after receiving\n");
    }

    return 0;   // everything worked!
}

int sendCiphertext(int socketFD, char ciphertext[]) {
    // create a file pointer and open the ciphertext in read only mode
    FILE* fp = fmemopen(ciphertext, strlen(ciphertext) + 1, "r");  

    char buffer[256];
    memset(buffer, '\0', sizeof(buffer));

    int status;

    // transmit the file
    while(fgets(buffer, 255, fp)) {
        int status = write(socketFD, buffer, strlen(buffer)); // write to the socket
        if(status < 0)
            error("enc_server error: writing ciphertext to the socket\n");

        memset(buffer, '\0', sizeof(buffer));

        status = read(socketFD, buffer, 255);
        if(status < 0)
            error("enc_server error: reading from the socket while writing ciphertext\n");
    }

    memset(buffer, '\0', sizeof(buffer));
    strcpy(buffer, "exit");
    
    status = write(socketFD, buffer, strlen(buffer));
    if(status < 0)
        error("enc_server error: transmitting exit to the socket\n");


    memset(buffer, '\0', sizeof(buffer));
    status = read(socketFD, buffer, 255);
    if(status < 0)
        error("enc_server error: reading from the socket while transmitting\n");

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

    receive(clientSocketFD, plaintext);
    // printf("SERVER: plaintext is: %s\n", plaintext);     // for debugging
    receive(clientSocketFD, keyfile);
    // printf("SERVER: keyfile is: %s\n", keyfile);         // for debugging
   
    // encode the plaintext using the keyfile, write to ciphertext
    encodeString(plaintext, keyfile, ciphertext);

    sendCiphertext(clientSocketFD, ciphertext);

    return 0;
}

int main(int argc, char *argv[]){
    if(argc < 2)
        error("enc_server error: not enough parameters\n");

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
            error("enc_server error: on accept\n");


        printf("enc_server: Connected to client running at host %d port %d\n", 
                                                    ntohs(clientAddress.sin_addr.s_addr),
                                                    ntohs(clientAddress.sin_port));

        if(fork() == 0) {
            // child process
            sendCode(clientSocketFD, "enc");    // send the code to enc_client (code is 'enc') 
            encrypt(clientSocketFD);            // get the files from the client and encrypt them 
            close(clientSocketFD);
            exit(0);
        }
        else
            close(clientSocketFD);              // parent process
    }

    close(socketFD);

    return 0;
}
