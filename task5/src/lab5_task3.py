import matplotlib.pyplot as plt

pool_lat = [int(line.strip()) for line in open("/home/anastasiya/work/srsRAN_4G/lab5/pool_latencies.log")]
malloc_lat = [int(line.strip()) for line in open("/home/anastasiya/work/srsRAN_4G/lab5/malloc_latencies.log")]

plt.figure(figsize=(10,6))
plt.hist(pool_lat, bins=200, alpha=0.7, label="Pool memory")
plt.hist(malloc_lat, bins=200, alpha=0.7, label="Malloc/free")
plt.xlabel("Латентность (ns)")
plt.ylabel("Итерация")
plt.title("Распределение задержки: Pool vs Malloc")
plt.legend()
plt.yscale('log')
plt.show()