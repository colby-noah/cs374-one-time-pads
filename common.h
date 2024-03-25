#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>         // strcmp(), strcpy()
#include <unistd.h>         // fork()
#include <sys/types.h>      // ssize_t
#include <sys/socket.h>     // accept()
#include <netinet/in.h>     // sockaddr_in
#include <netdb.h>          // gethostbyname()
#include <signal.h>         // signal(), in server.c files
#include <time.h>           // for keygen.c

// error function used for reporting issues
void error(const char *msg) { 
    perror(msg); 
    exit(1); 
} 

// takes in an ASCII integer and returns its index 0-26 (A=0, space=26)
int asciiToNum(char c) {
    // space character
    if(c == 32)
        return 26;
    
    // all capital letters
    return c - 65;      // ASCII val - 65 = index
}

// takes in an index 0-26 (A=0, space=26) and returns its ASCII value
int numToAscii(int num) {
    // space character
    if(num == 26) 
        return 32;

    // all capital letters
    return num + 65;    // index + 65 = ASCII val
}

// checks a file for 'bad' characters, takes in a file pointer and the name of the process
int hasBadChar(FILE* fp, char* source) {
    if(fp == NULL) {
        fprintf(stderr, "%s error: null file pointer passed to hasBadChar()\n", source);
        exit(1);
    }

    fseek(fp, 0L, SEEK_SET);    // beginning of the file

    int character;
    while(!feof(fp)) {
        character = fgetc(fp);
        if((character < 'A' || character > 'Z')
                            && character != ' '
                            && character != '\n'
                            && character != EOF) {
            return 1;           // file is invalid
        } 
    }

    fseek(fp, 0L, SEEK_SET);    // move back to the beginning of the file
    return 0;                   // file is valid
}

// returns the size of a file
int fileSize(FILE* fp) {
    fseek(fp, 0L, SEEK_END);
    int size = (int) ftell(fp);  // cast as int
    if(size < 0)
        error("enc_client error: failed to calculate file size\n");

    fseek(fp, 0L, SEEK_SET);    // move back to the beginning of the file

    return size;
}

// writes the file to the provided socket
int transmitFile(int socketFD, FILE* fp, char source[]) {
    char buffer[256];
    memset(buffer, '\0', sizeof(buffer));

    int status;

    // transmit the file
    while(fgets(buffer, 255, fp)) {
        int status = write(socketFD, buffer, strlen(buffer));
        if(status < 0) {
            fprintf(stderr, "%s error: transmitting file to the socket\n", source);
            exit(1);
        }

        memset(buffer, '\0', sizeof(buffer));

        status = read(socketFD, buffer, 255);
        if(status < 0) {
            fprintf(stderr, "%s error: reading from the socket while transmitting\n", source); 
            exit(1);
        }
    }

    memset(buffer, '\0', sizeof(buffer));
    strcpy(buffer, "exit");
    
    status = write(socketFD, buffer, strlen(buffer));

    if(status < 0) {
        fprintf(stderr, "%s error: transmitting exit to the socket\n", source); 
        exit(1);
    }

    memset(buffer, '\0', sizeof(buffer));
    status = read(socketFD, buffer, 255);
    if(status < 0) {
        fprintf(stderr, "%s error: reading from the socket while transmitting\n", source);
        exit(1);
    }

    return 0;   // everything worked!
}


/*      CLIENT FUNCTIONS      */
// set up the socket 
int setupClientSocket(int portNumber, char source[]) {
    // get the DNS entry for this host name
    struct hostent* hostInfo = gethostbyname("localhost"); 
    if(hostInfo == NULL) {
        fprintf(stderr, "%s error: no such host\n", source);
        exit(1);
    } 

    int socketFD = socket(AF_INET, SOCK_STREAM, 0); 
    if(socketFD < 0) {
        fprintf(stderr, "%s error: opening socket\n", source);
        exit(1);
    }

    struct sockaddr_in serverAddress;

    // clear out the address struct
    memset((char*) &serverAddress, '\0', sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;           // address should be network capable
    serverAddress.sin_port = htons(portNumber);   // store the port number

    // copy the first IP address from the DNS entry to sin_addr.s_addr
    memcpy((char*)&serverAddress.sin_addr.s_addr, 
                hostInfo->h_addr_list[0],
                hostInfo->h_length);

    // connect to server
    if(connect(socketFD, (struct sockaddr*) &serverAddress, sizeof(serverAddress)) < 0) {
        fprintf(stderr, "%s error: could not contact enc_server on port %d\n", source, portNumber);
        exit(1);
    }

    return socketFD;
}

// connect to a server socket and verify with a code 
void connectServer(int socketFD, char* code, char source[]) {
    char buffer[256];
    strcpy(buffer, code); // copy the code to the buffer

    int status = write(socketFD, buffer, strlen(buffer)); // write to the socket
    if(status < 0) {
        fprintf(stderr, "%s error: writing to the socket\n", source);
        exit(1);
    }

    memset(buffer, '\0', sizeof(buffer));

    status = read(socketFD, buffer, 255);
    if(status < 0) {
        fprintf(stderr, "%s error: reading from the socket\n", source);
        exit(1);
    }

    if(strcmp(buffer, code)) {
        close(socketFD);
        fprintf(stderr, "%s error: connection rejected, code does not match\n", source);
        exit(1);
    }
}

// receives from the provided socket and stores results in str
int receive(int socketFD, char str[], char source[]) {
    char buffer[256];
    int loop = 1;
    int status;

    while(loop) {
        memset(buffer, '\0', sizeof(buffer));

        status = read(socketFD, buffer, 255);
        if(status < 0) { 
            fprintf(stderr, "%s error: reading from the socket while receiving\n", source);
            exit(1);
        }

        if(strcmp(buffer, "exit") == 0)
            loop = 0; // exit code received, end the loop
        else
            strcat(str, buffer); // print the data received
        
        memset(buffer, '\0', sizeof(buffer));
        strcpy(buffer, "ack");  // acknowledge transmission was received

        status = write(socketFD, buffer, strlen(buffer));
        if(status < 0) { 
            fprintf(stderr, "%s error: transmitting ack to the socket after receiving\n", source);
            exit(1);
        }
    }

    return 0;   // everything worked!
}

/*      SERVER FUNCTIONS      */
// set up the socket 
int setupServerSocket(int portNumber, char source[]) {
    // create the socket that will listen for connections
    int socketFD = socket(AF_INET, SOCK_STREAM, 0); 
    if(socketFD < 0) {
        fprintf(stderr, "%s error: opening socket\n", source);
        exit(1);
    }

    struct sockaddr_in serverAddress;

    // clear out the address struct
    memset((char*) &serverAddress, '\0', sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;           // address should be network capable
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(portNumber);   // store the port number

    // associate the socket to the port
    if(bind(socketFD, (struct sockaddr *) &serverAddress, sizeof(serverAddress)) < 0) {
        fprintf(stderr, "%s error: on binding\n", source);
        exit(1);
    }

    // client connection queue, support up to 5 connections
    listen(socketFD, 5);

    return socketFD;
}

// send the provided code to the socket
void sendCode(int socketFD, char* code, char source[]) {
    char buffer[256];
    char clientData[256];

    memset(buffer, '\0', sizeof(buffer));

    int status = read(socketFD, buffer, 255); 
    if(status < 0) {
        fprintf(stderr, "%s error: reading from the socket\n", source);
        exit(1);
    }

    strcpy(clientData, buffer);
    memset(buffer, '\0', sizeof(buffer));
    strcpy(buffer, code);

    status = write(socketFD, buffer, strlen(buffer));
    if(status < 0) {
        fprintf(stderr, "%s error: writing to the socket\n", source);
        exit(1);
    }

    if(strcmp(clientData, code)) {
        close(socketFD);
        fprintf(stderr, "%s error: connection rejected, code does not match\n", source);
        exit(1);
    }
}
