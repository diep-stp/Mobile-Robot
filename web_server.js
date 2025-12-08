const net = require('net');
// const http = require('http');

const server = net.createServer((socket) => {
    socket.on('data', (buffer) => {
         const request = buffer.toString('utf-8');
         // const [requestLine] = request.split('\r\n');
         // const [method, path] = requestLine.split(' ');
         console.log(`Received request: ${method} ${path}`)
      });
   });
server.listen(8080, () => {
   console.log('Server listening on port 8080');
});