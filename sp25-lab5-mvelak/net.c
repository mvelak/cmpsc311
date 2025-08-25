#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <err.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include "net.h"
#include "jbod.h"

/* the client socket descriptor for the connection to the server */
int cli_sd = -1;

/* attempts to read n (len) bytes from fd; returns true on success and false on failure. 
It may need to call the system call "read" multiple times to reach the given size len. 
*/
static bool nread(int fd, int len, uint8_t *buf) {
  int res;

  while (len > 0) {
    res = read(fd, buf, len);
    if (res == -1) return false;
    // Reduce remaining length and increase the buffer pointer
    len -= res;
    buf += res;
  }
  
  return true;
}


/* attempts to write n bytes to fd; returns true on success and false on failure 
It may need to call the system call "write" multiple times to reach the size len.
*/
static bool nwrite(int fd, int len, uint8_t *buf) {
  int res;

  while (len > 0) {
    res = write(fd, buf, len);
    if (res == -1) return false;
    // Reduce remaining length and increase the buffer pointer
    len -= res;
    buf += res;
  }
  
  return true;
}


/* Through this function call the client attempts to receive a packet from sd 
(i.e., receiving a response from the server.). It happens after the client previously 
forwarded a jbod operation call via a request message to the server.  
It returns true on success and false on failure. 
The values of the parameters (including op, ret, block) will be returned to the caller of this function: 

op - the address to store the jbod "opcode"  
ret - the address to store the return value of the server side calling the corresponding jbod_operation function.
block - holds the received block content if existing (e.g., when the op command is JBOD_READ_BLOCK)

In your implementation, you can read the packet header first (i.e., read HEADER_LEN bytes first), 
and then use the length field in the header to determine whether it is needed to read 
a block of data from the server. You may use the above nread function here.  
*/
static bool recv_packet(int sd, uint32_t *op, uint16_t *ret, uint8_t *block) {
  uint8_t packet_header[HEADER_LEN];
  uint16_t length;

  if (nread(sd, HEADER_LEN, packet_header) == false) return false;

  // Copying and converting the recieved values from the packet header to the value of our parameters
  memcpy(&length, packet_header, sizeof(uint8_t) * 2);
  memcpy(op, (packet_header + 2), sizeof(uint8_t) * 4);
  memcpy(ret, (packet_header + 6), sizeof(uint8_t) * 2);
  length = ntohs(length);
  *op = ntohl(*op);
  *ret = ntohs(*ret);
  
  // It is only necessary to read the block field if the packet header tells us the length is that large
  if (length > HEADER_LEN) {
    nread(sd, JBOD_BLOCK_SIZE, block);
  }
  
  return true;
}



/* The client attempts to send a jbod request packet to sd (i.e., the server socket here); 
returns true on success and false on failure. 

op - the opcode. 
block- when the command is JBOD_WRITE_BLOCK, the block will contain data to write to the server jbod system;
otherwise it is NULL.

The above information (when applicable) has to be wrapped into a jbod request packet (format specified in readme).
You may call the above nwrite function to do the actual sending.  
*/
static bool send_packet(int sd, uint32_t op, uint8_t *block) {  
  // If we are writing we need to allocate enough space in the packet for the length, opcode, return code, and block
  if ((op & 0x3F) == JBOD_WRITE_BLOCK) {
    uint8_t packet[HEADER_LEN + JBOD_BLOCK_SIZE];
    uint16_t length = htons(HEADER_LEN + JBOD_BLOCK_SIZE);
    uint32_t opcode = htonl(op);
    uint16_t returncode = htons(0);

    // Copying the values to the packet we are sending to the server
    memcpy(packet, &length, sizeof(uint8_t) * 2);
    memcpy((packet + 2), &opcode, sizeof(uint8_t) * 4);
    memcpy((packet + 6), &returncode, sizeof(uint8_t) * 2);
    memcpy((packet + 8), block, sizeof(uint8_t) * 256);

    // Sending the packet
    if (nwrite(sd, HEADER_LEN + JBOD_BLOCK_SIZE, packet) == false) return false;
  }
  // Any other case we only need to allocate enough space for the length, opcode, and return code
  else {
    uint8_t packet[HEADER_LEN];
    uint16_t length = htons(HEADER_LEN);
    uint32_t opcode = htonl(op);
    uint16_t returncode = htons(0);

    // Copying the values into the packet we are sending to the server
    memcpy(packet, &length, sizeof(uint8_t) * 2);
    memcpy((packet + 2), &opcode, sizeof(uint8_t) * 4);
    memcpy((packet + 6), &returncode, sizeof(uint8_t) * 2);

    // Sending the packet
    if (nwrite(sd, HEADER_LEN, packet) == false) return false; 
  }

  return true;
}



/* attempts to connect to server and set the global cli_sd variable to the
 * socket; returns true if successful and false if not. 
 * this function will be invoked by tester to connect to the server at given ip and port.
 * you will not call it in mdadm.c
*/
bool jbod_connect(const char *ip, uint16_t port) {
  struct sockaddr_in caddr;

  // Setting up address info
  caddr.sin_family = AF_INET;
  caddr.sin_port = htons(port);
  // On failure converting the ip address return false
  if (inet_pton(AF_INET, ip, &(caddr.sin_addr)) == 0) return false;

  // Creating and connecting socket
  cli_sd = socket(AF_INET, SOCK_STREAM, 0);
  // On failure connecting return false
  if (connect(cli_sd, (const struct sockaddr *) &caddr, sizeof(caddr)) == -1) return false;

  return true;
}


/* disconnects from the server and resets cli_sd */
void jbod_disconnect(void) {
  close(cli_sd);
  cli_sd = -1;
}


/* sends the JBOD operation to the server (use the send_packet function) and receives 
(use the recv_packet function) and processes the response. 

The meaning of each parameter is the same as in the original jbod_operation function. 
return: 0 means success, -1 means failure.
*/
int jbod_client_operation(uint32_t op, uint8_t *block) {
  uint16_t ret = -1;
  
  if (send_packet(cli_sd, op, block) == false) return -1;
  if (recv_packet(cli_sd, &op, &ret, block) == false) return -1;

  return ret;
}
