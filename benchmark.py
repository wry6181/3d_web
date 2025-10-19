import time
import requests
from concurrent.futures import ThreadPoolExecutor, as_completed

URL = "http://localhost:8080/hello"
NUM_REQUESTS = 100000  # Total requests
CONCURRENCY = 10000  # Simultaneous connections


def make_request():
    try:
        response = requests.get(URL, timeout=5)
        return response.status_code == 200
    except Exception:
        return False


start_time = time.time()
success_count = 0

with ThreadPoolExecutor(max_workers=CONCURRENCY) as executor:
    futures = [executor.submit(make_request) for _ in range(NUM_REQUESTS)]
    for future in as_completed(futures):
        if future.result():
            success_count += 1

duration = time.time() - start_time
req_per_sec = NUM_REQUESTS / duration if duration > 0 else 0

print(f"Completed {success_count}/{NUM_REQUESTS} requests successfully.")
print(f"Duration: {duration:.2f} seconds")
print(f"Requests per second: {req_per_sec:.2f}")
print(f"Concurrency level tested: {CONCURRENCY}")
print("\nTo test higher concurrency, increase CONCURRENCY and NUM_REQUESTS.")
