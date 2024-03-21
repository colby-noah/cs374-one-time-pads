#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <signal.h>

// Error function used for reporting issues
void error(const char *msg) {
    perror(msg);
    exit(1);
} 

// Set up the socket 
int setupServerSocket(int portNumber) {
    // Create the socket that will listen for connections
    int socketFD = socket(AF_INET, SOCK_STREAM, 0); 
    if(socketFD < 0)
        error("SERVER: ERROR opening socket");

    struct sockaddr_in serverAddress;

    // clear out the address struct
    memset((char*) &serverAddress, '\0', sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;           // address should be network capable
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(portNumber);   // store the port number

    // Associate the socket to the port
    if(bind(socketFD, (struct sockaddr *)&serverAddress, sizeof(serverAddress)) < 0)
        error("SERVER: ERROR on binding\n");

    // client connection queue
    listen(socketFD, 5);

    return socketFD;
}

void sendCode(int socketFD, char* code) {
    char buffer[256];
    char clientData[256];

    memset(buffer, '\0', sizeof(buffer));

    int status = read(socketFD, buffer, 255); 
    if(status < 0)
        error("SERVER: ERROR reading from the socket\n");

    strcpy(clientData, buffer);
    memset(buffer, '\0', sizeof(buffer));
    strcpy(buffer, code);

    status = write(socketFD, buffer, strlen(buffer));
    if(status < 0)
        error("SERVER: ERROR writing to the socket\n");

    if(strcmp(clientData, code)) {
        close(socketFD);
        error("SERVER: ERROR server not found\n");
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
            error("SERVER: ERROR reading from the socket while receiving\n");

        if(strcmp(buffer, "exit") == 0)
            loop = 0; // exit code received, end the loop
        else
            strcat(str, buffer); // print the data received
        
        memset(buffer, '\0', sizeof(buffer));
        strcpy(buffer, "ack");  // acknowledge transmission was received

        status = write(socketFD, buffer, strlen(buffer));
        if(status < 0)
                error("SERVER: ERROR transmitting ack to the socket after receiving\n");
    }

    return 0;   // everything worked!
}

int encrypt(int clientSocketFD) {
    char plaintext[10000];
    char keyfile[10000];
    // char ciphertext[10000];

    receive(clientSocketFD, plaintext);
    // printf("SERVER: plaintext is: %s\n", plaintext);     // for debugging
    receive(clientSocketFD, keyfile);
    // printf("SERVER: keyfile is: %s\n", keyfile);         // for debugging

    return 0;
}

int main(int argc, char *argv[]){
    if(argc < 2)
        error("SERVER: ERROR not enough parameters\n");

    int clientSocketFD;
    // Create the socket that will listen for connections
    int socketFD = setupServerSocket(atoi(argv[1]));

    socklen_t clientLength;
    struct sockaddr_in clientAddress;
    signal(SIGCHLD, SIG_IGN);

    while(1) {
        clientLength = sizeof(clientAddress);
        clientSocketFD = accept(socketFD, (struct sockaddr *) &clientAddress, &clientLength);
        if(clientSocketFD < 0)
            error("SERVER: ERROR on accept\n");


        printf("SERVER: Connected to client running at host %d port %d\n", 
                                                    ntohs(clientAddress.sin_addr.s_addr),
                                                    ntohs(clientAddress.sin_port));

        if(fork() == 0) {
            // child process
            sendCode(clientSocketFD, "enc");    // send the code to enc_client (code is 'enc') 
            encrypt(clientSocketFD);            // get the files from the client and encrypt them 
            exit(0);
            close(clientSocketFD);
        }
        else
            close(clientSocketFD);              // parent process
    }

    close(socketFD);

    return 0;
}
