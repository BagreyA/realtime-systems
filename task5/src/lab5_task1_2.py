import matplotlib.pyplot as plt

data1 = [line.split() for line in open("/home/anastasiya/work/srsRAN_4G/lab5/task1.log")]
iter1 = [int(x[0]) for x in data1]
latency1 = [int(x[1]) for x in data1]

data2 = [line.split() for line in open("/home/anastasiya/work/srsRAN_4G/lab5/task2.log")]
iter2 = [int(x[0]) for x in data2]
latency2 = [int(x[1]) for x in data2]

plt.plot(iter1, latency1, label="Без mlockall")
plt.plot(iter2, latency2, label="С mlockall")
plt.xlabel("Итерация")
plt.ylabel("Латентность (нс)")
plt.legend()
plt.show()