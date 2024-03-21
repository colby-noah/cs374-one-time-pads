This program can create a key, encrypt a plaintext file, and decrypt it.

To compile: make

To run:
    Generate a key:         keygen *size* > *file name*
    Start enc_server:       enc_server *random port number* &
    Run enc_client:         enc_client *plaintext* *key file* *enc_server port number* > *ciphertext name*
    Start dec_server:       dec_server *different random port number* &
    Run dec_client:         dec_client *ciphertext* *key file* *dec_server port number* > *result*

Ignore after '>' to output to the console.

Have fun!
