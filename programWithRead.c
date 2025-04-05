#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <filename> <mode>\n", argv[0]);
        return EXIT_FAILURE;
    }
    //load from cmd(terminal) the file that we want
    int file = open(argv[1], O_RDONLY);
    if (file == -1) {
        perror("Error opening file");
        return EXIT_FAILURE;
    }

    //sequential method reading 1000bytes, once a time.
    if (strcmp(argv[2], "sequential") == 0) {
        char buffer;
        ssize_t bytesRead;

        for (int i = 0; i < 1000; ++i) {
            bytesRead = read(file, &buffer, 1);
            if (bytesRead <= 0) {
                break;  //exit if there are not more bytes to read
            }
        }
    

    
    }////irregular method reading one byte in the beginning and one from the end of the file, 500times
    else if (strcmp(argv[2], "irregular") == 0) {
        char buffer;
        size_t bytesRead;

        for (int i = 1; i <= 500; ++i) {
            lseek(file,i-1,SEEK_SET);   //consor to i-1 byte
            bytesRead = read(file, &buffer, 1); //read the Byte
            lseek(file, 1-i,SEEK_END);  //consor to 1-i byte
            bytesRead = read(file, &buffer, 1); //read the Byte
        }
    } else {
        fprintf(stderr, "Invalid mode. Use 'sequential' or 'irregular'\n");
    }

    close(file);

    return EXIT_SUCCESS;
}