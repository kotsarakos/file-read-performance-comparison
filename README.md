
# File Read Performance Comparison

This project compares the execution speeds of the `read` and `fread` system calls for reading data from files. It implements two methods of reading:

1. **Sequential**: Reads 1000 bytes from a file sequentially, one byte at a time.
2. **Irregular**: Reads 500 bytes by alternating between the first byte and the last byte of the file.

You can choose between these methods by passing the desired mode as a command-line argument.

## How It Works

The program takes a file and a reading method as input. The file is opened in binary mode, and the reading method is determined by the mode specified by the user. The two methods of reading are:

- **Sequential method**: The program reads the file byte by byte in sequential order, seeking one byte at a time.
  
- **Irregular method**: The program reads the file by seeking the first byte and then the last byte, repeating this process 500 times.

## Usage

To run the program, use the following command:

```
./program_name <filename> <mode>
```

Where:
- `<filename>` is the path to the file you want to read.
- `<mode>` can be either `sequential` or `irregular` to specify the reading method.

### Example:

```
./program_name example.txt sequential
```

This will read the file `example.txt` using the sequential method.

## Dependencies

- C Standard Library (`stdio.h`, `stdlib.h`, `string.h`, etc.)
- Unix System Calls (`unistd.h`, `fcntl.h`)

## Short Description

This project benchmarks the performance of `read` vs `fread` by reading a file using sequential and irregular access patterns, comparing how quickly data can be retrieved in each case.

## Author

**Konstantinos Kotsaras**
Department of Informatics and Telecommunications
Harokopio University

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
