#include <arpa/inet.h>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <future>
#include <iostream>
#include <mutex>
#include <netinet/in.h>
#include <nlohmann/json.hpp>
#include <queue>
#include <string>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

// Task class (simplified for void tasks)
template <typename T> class Task {
public:
  template <typename F> Task(F &&f) : func(std::forward<F>(f)) {}

  auto operator()() -> std::future<T> {
    std::promise<T> prom;
    auto future = prom.get_future();
    auto task = [this, p = std::move(prom)]() mutable {
      try {
        if constexpr (std::is_void_v<T>) {
          func();
          p.set_value();
        } else {
          p.set_value(func());
        }
      } catch (...) {
        p.set_exception(std::current_exception());
      }
    };
    return std::async(std::launch::deferred, std::move(task)).share();
  }

private:
  std::function<T()> func;
};

// ThreadPool class
class ThreadPool {
public:
  explicit ThreadPool(std::size_t size) : stop(false) {
    for (std::size_t i = 0; i < size; ++i) {
      workers.emplace_back([this] {
        while (true) {
          std::function<void()> task;
          {
            std::unique_lock<std::mutex> lock(queue_mutex);
            condition.wait(lock, [this] { return stop || !tasks.empty(); });
            if (stop && tasks.empty())
              return;
            task = std::move(tasks.front());
            tasks.pop();
          }
          task();
        }
      });
    }
  }

  ~ThreadPool() {
    {
      std::unique_lock<std::mutex> lock(queue_mutex);
      stop = true;
    }
    condition.notify_all();
    for (std::thread &worker : workers) {
      if (worker.joinable()) {
        worker.join();
      }
    }
  }

  template <typename F>
  auto enqueue(F &&f) -> std::future<std::invoke_result_t<F>> {
    using return_type = std::invoke_result_t<F>;
    auto task =
        std::make_shared<std::packaged_task<return_type()>>(std::forward<F>(f));
    auto future = task->get_future();
    {
      std::unique_lock<std::mutex> lock(queue_mutex);
      if (stop)
        throw std::runtime_error("Enqueue on stopped ThreadPool");
      tasks.emplace([task]() { (*task)(); });
    }
    condition.notify_one();
    return future;
  }

private:
  std::vector<std::thread> workers;
  std::queue<std::function<void()>> tasks;
  std::mutex queue_mutex;
  std::condition_variable condition;
  std::atomic<bool> stop;
};

// Function to handle HTTP requests
void handle_request(int client_socket) {
  char buffer[1024] = {0};
  read(client_socket, buffer, 1024);

  // Simple request parsing (GET requests only)
  std::string request(buffer);
  std::string response;
  if (request.find("GET /hello HTTP/1.1") != std::string::npos) {
    nlohmann::json json_obj;
    json_obj["message"] = "Hello JSON";
    std::string json_str = json_obj.dump();
    response = "HTTP/1.1 200 OK\r\nContent-Type: "
               "application/json\r\nContent-Length: " +
               std::to_string(json_str.size()) + "\r\n\r\n" + json_str;
  } else {
    response = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n";
  }

  send(client_socket, response.c_str(), response.size(), 0);
  close(client_socket);
}

int main() {
  // Create thread pool with 4 threads
  ThreadPool pool(4);

  // Set up server socket
  int server_fd, client_socket;
  struct sockaddr_in address;
  int opt = 1;
  int addrlen = sizeof(address);

  // Create socket
  if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
    perror("socket failed");
    exit(EXIT_FAILURE);
  }

  // Set socket options (use SO_REUSEADDR only for portability)
  if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
    perror("setsockopt failed");
    close(server_fd);
    exit(EXIT_FAILURE);
  }

  // Configure address
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY;
  address.sin_port = htons(8080);

  // Bind socket
  if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
    perror("bind failed");
    close(server_fd);
    exit(EXIT_FAILURE);
  }

  // Listen for connections
  if (listen(server_fd, 10) < 0) {
    perror("listen failed");
    close(server_fd);
    exit(EXIT_FAILURE);
  }

  std::cout << "Server listening on port 8080..." << std::endl;

  // Accept loop
  while (true) {
    if ((client_socket = accept(server_fd, (struct sockaddr *)&address,
                                (socklen_t *)&addrlen)) < 0) {
      perror("accept failed");
      continue;
    }

    // Enqueue request handling to thread pool
    pool.enqueue([client_socket]() { handle_request(client_socket); });
  }

  close(server_fd);
  return 0;
}
