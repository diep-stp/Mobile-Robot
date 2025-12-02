const socket = io();

// Gửi lệnh
function sendCmd(cmd) {
  socket.emit('command', cmd);
}

// Nhận dữ liệu từ server
socket.on('mqtt', (data) => {
  const div = document.getElementById('status');
  div.innerHTML += `<p>${data.topic}: ${data.message}</p>`;
});
