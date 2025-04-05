#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <filename> <mode>\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    //load from cmd(terminal) the file that we want
    FILE *file = fopen(argv[1], "rb"); // Open in binary mode
    if (file == NULL) {
        perror("Error opening file");
        return EXIT_FAILURE;
    }
    
    //sequential method reading 1000bytes, once a time
    if (strcmp(argv[2], "sequential") == 0) {
        char buffer;
        size_t bytesRead;

        for (int i = 0; i < 1000; ++i) {
            fseek(file, i, SEEK_SET);   // Cursor to i byte
            bytesRead = fread(&buffer, 1, 1, file); // Read the byte
            if (bytesRead <= 0) {
                break; // Exit if there are no more bytes to read
            }
        }

    }//irregular method reading one byte in the beginning and one from the end of the file, 500times 
    else if (strcmp(argv[2], "irregular") == 0) {
        char buffer;
        size_t bytesRead;

        for (int i = 1; i <= 500; ++i) {
            fseek(file, i - 1, SEEK_SET);   // Cursor to i-1 byte
            bytesRead = fread(&buffer, 1, 1, file); // Read the byte
            fseek(file, 1 - i, SEEK_END);  // Cursor to 1-i byte
            bytesRead = fread(&buffer, 1, 1, file); // Read the byte
        }
    } else {
        fprintf(stderr, "Invalid mode. Use 'sequential' or 'irregular'\n");
    }

    fclose(file);

    return EXIT_SUCCESS;
}
