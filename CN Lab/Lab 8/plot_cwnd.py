
import numpy as np
import matplotlib.pyplot as plt

# Read simulation time and congestion window from ns-3
data = np.loadtxt("cwnd.dat", ndmin=2)

if data.size == 0 or data.shape[1] < 2:
    raise ValueError("cwnd.dat contains no valid data.")

time = data[:, 0]
cwnd = data[:, 1]

# Plot congestion window against simulation time
plt.figure(figsize=(10, 5))
plt.plot(time, cwnd, marker=".", markersize=3,
         linewidth=1.5, label="TCP NewReno")

plt.xlabel("Simulation Time (seconds)")
plt.ylabel("Congestion Window (bytes)")
plt.title("TCP Congestion Control in ns-3")

plt.grid(True)
plt.legend()
plt.tight_layout()

plt.savefig("cwnd.png", dpi=200)
plt.show()
