const http = require("http");
const cluster = require("cluster");
const numCPUs = require("os").cpus().length; // Use all CPU cores (10 on M1 Max)

if (cluster.isMaster) {
  console.log(`Master ${process.pid} is running`);
  // Fork workers for each CPU core
  for (let i = 0; i < numCPUs; i++) {
    cluster.fork();
  }
  cluster.on("exit", (worker, code, signal) => {
    console.log(`Worker ${worker.process.pid} died`);
    cluster.fork(); // Restart dead worker
  });
} else {
  // Worker process
  const port = 8080;

  // Precomputed responses
  const helloResponse = JSON.stringify({ message: "Hello JSON" });
  const helloHeaders = {
    "Content-Type": "application/json",
    "Content-Length": Buffer.byteLength(helloResponse),
    Connection: "keep-alive",
  };
  const notFoundResponse = "";
  const notFoundHeaders = {
    "Content-Type": "text/plain",
    "Content-Length": 0,
    Connection: "keep-alive",
  };

  // Create server
  const server = http.createServer((req, res) => {
    if (req.method === "GET" && req.url === "/hello") {
      res.writeHead(200, helloHeaders);
      res.end(helloResponse);
    } else {
      res.writeHead(404, notFoundHeaders);
      res.end(notFoundResponse);
    }
  });

  // Tune server for high concurrency
  server.keepAliveTimeout = 60000; // 60 seconds
  server.maxConnections = 65536; // High connection limit
  server.setTimeout(0); // Disable timeout

  // Start server
  server.listen(port, "0.0.0.0", () => {
    console.log(`Worker ${process.pid} listening on port ${port}...`);
  });

  // Error handling
  server.on("error", (err) => {
    console.error(`Worker ${process.pid} error: ${err.message}`);
  });

  // Increase max sockets
  http.globalAgent.maxSockets = 65536;
}
