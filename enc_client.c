#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>      // ssize_t
#include <sys/socket.h>     // send(),recv()
#include <netdb.h>          // gethostbyname()

/**
* Client code
* 1. Create a socket and connect to the server specified in the command arugments.
* 2. Prompt the user for input and send that input as a message to the server.
* 3. Print the message received from the server and exit the program.
*/

// Error function used for reporting issues
void error(const char *msg) { 
    perror(msg); 
    exit(1); 
} 

int fileSize(FILE* fp) {
    fseek(fp, 0L, SEEK_END);
    int size = (int)ftell(fp); // cast as int
    if(size < 0)
        error("CLIENT: ERROR failed to calculate file size\n");

    fseek(fp, 0L, SEEK_SET); // move back to the beginning of the file

    return size;
}

// checks a file for 'bad' characters, takes in a file pointer
int checkFile(FILE* fp) {
    if(fp == NULL)
        error("CLIENT: ERROR null file pointer in checkFile()");

    fseek(fp, 0L, SEEK_SET); // beginning of the file

    int character;
    while(!feof(fp)) {
        character = fgetc(fp);
        if((character < 'A' || character > 'Z')
                            && character != ' '
                            && character != '\n'
                            && character != EOF) {
            return 1; // file is invalid
        } 
    }

    fseek(fp, 0L, SEEK_SET); // move back to the beginning of the file
    return 0; // file is valid
}

// Set up the socket 
int setupSocket(int portNumber) {

    // Get the DNS entry for this host name
    struct hostent* hostInfo = gethostbyname("localhost"); 
    if(hostInfo == NULL) 
        error("CLIENT: ERROR, no such host\n"); 

    int socketFD = socket(AF_INET, SOCK_STREAM, 0); 
    if(socketFD < 0)
        error("CLIENT: ERROR opening socket");


    // bzero((char *) &serverAddress, sizeof(serverAddress));
    // copy the server ip into the hostInfo ip, this line honestly scares me and just kinda works
    // bcopy((char*)hostInfo->h_addr, (char*)&serverAddress->sin_addr->sin_addr, hostInfo->h_length);

    struct sockaddr_in serverAddress;

    // clear out the address struct
    memset((char*) &serverAddress, '\0', sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;           // address should be network capable
    serverAddress.sin_port = htons(portNumber);   // store the port number

    // Copy the first IP address from the DNS entry to sin_addr.s_addr
    memcpy((char*)&serverAddress.sin_addr.s_addr, 
                hostInfo->h_addr_list[0],
                hostInfo->h_length);

    // Connect to server
    if(connect(socketFD, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) < 0)
        error("CLIENT: ERROR connecting");

    return socketFD;
}

// connect to enc_server and verify that it is not anything else
void connectEncServer(int socketFD, char* code) {
    char buffer[256];
    strcpy(buffer, code); // copy the code to the buffer

    int status = write(socketFD, buffer, strlen(buffer)); // write to the socket
    if(status < 0)
        error("CLIENT: ERROR writing to the socket\n");

    memset(buffer, '\0', sizeof(buffer));

    status = read(socketFD, buffer, 255);
    if(status < 0)
        error("CLIENT: ERROR reading from the socket\n");

    if(strcmp(buffer, code)) {
        close(socketFD);
        error("CLIENT: ERROR code did not match\n");
    }
}

int transmit(int socketFD, FILE* fp) {
    char buffer[256];
    memset(buffer, '\0', sizeof(buffer));

    int status;

    // transmit the file
    while(fgets(buffer, 255, fp)) {
        int status = write(socketFD, buffer, strlen(buffer));
        if(status < 0)
            error("CLIENT: ERROR transmitting file to the socket\n");

        memset(buffer, '\0', sizeof(buffer));

        status = read(socketFD, buffer, 255);
        if(status < 0)
            error("CLIENT: ERROR reading from the socket while transmitting\n");
    }

    memset(buffer, '\0', sizeof(buffer));
    strcpy(buffer, "exit");
    
    status = write(socketFD, buffer, strlen(buffer));
    if(status < 0)
        error("CLIENT: ERROR transmitting exit to the socket\n");


    memset(buffer, '\0', sizeof(buffer));
    status = read(socketFD, buffer, 255);
    if(status < 0)
        error("CLIENT: ERROR reading from the socket while transmitting\n");

    return 0;   // everything worked!
}

int receive(int socketFD, char str[]) {
    char buffer[256];
    int loop = 1;
    int status;

    while(loop) {
        memset(buffer, '\0', sizeof(buffer));
        status = read(socketFD, buffer, 255);
        if(status < 0) 
            error("CLIENT: ERROR reading from the socket while receiving\n");

        if(strcmp(buffer, "exit") == 0)
            loop = 0; // exit code received, end the loop
        else
            strcat(str, buffer); // print the data received
        
        memset(buffer, '\0', sizeof(buffer));
        strcpy(buffer, "ack");  // acknowledge transmission was received

        status = write(socketFD, buffer, strlen(buffer));
        if(status < 0)
                error("CLIENT: ERROR transmitting ack to the socket after receiving\n");
    }

    return 0;   // everything worked!
}

int main(int argc, char *argv[]) {
    // check for correct number of parameters
    if(argc < 3)
        error("CLIENT: ERROR not enough parameters\n");
    
    FILE *plaintextFP, *keyfileFP;  // file pointers

    // attempt to open both files in read only mode
    plaintextFP = fopen(argv[1], "r");
    keyfileFP = fopen(argv[2], "r");

    if(plaintextFP == NULL)
        error("CLIENT: ERROR opening the plaintext file\n");
    if(keyfileFP == NULL)
        error("CLIENT: ERROR opening the key file\n");

    // check if the plaintext is larger than the key file
    if(fileSize(plaintextFP) >= fileSize(keyfileFP)) {
        fprintf(stderr, "CLIENT: ERROR key '%s' is too short\n", argv[2]);
        exit(1);
    }

    // check both files for invalid characters (function will return 1)
    if(checkFile(plaintextFP))
        error("CLIENT: ERROR invalid character in plaintext\n");
    if(checkFile(keyfileFP))
        error("CLIENT: ERROR invalid character in key file\n");

    // setup and connect to the socket
    int socketFD = setupSocket(atoi(argv[3]));

    // listen for code from enc_server, exits if wrong code
    connectEncServer(socketFD, "enc");

    transmit(socketFD, plaintextFP);
    transmit(socketFD, keyfileFP);

    fclose(plaintextFP);
    fclose(keyfileFP);

    char ciphertext[10000];
    receive(socketFD, ciphertext);

    // Close the socket
    close(socketFD); 

    printf("%s\n", ciphertext);

    return 0;
}
