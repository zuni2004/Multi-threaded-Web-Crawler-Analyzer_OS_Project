import pandas as pd
import seaborn as sns
import matplotlib.pyplot as plt

try:
    data = pd.read_csv('timing_results.csv')
except FileNotFoundError:
    print("Error: timing_results.csv not found.")
    exit(1)

data = data.sort_values(by="Threads")

sns.set(style="whitegrid")
plt.figure(figsize=(10, 6))
sns.lineplot(data=data, x="Threads", y="TimeSeconds", hue="ChunkSize", marker="o", palette="tab10")

plt.title("Thread Count vs Completion Time", fontsize=14)
plt.xlabel("Number of Threads", fontsize=12)
plt.ylabel("Completion Time (seconds)", fontsize=12)
plt.legend(title="Chunk Size", title_fontsize=10)
plt.xticks(data["Threads"].unique())  
plt.tight_layout()

plt.savefig("profiling_plot.png", dpi=300)
print("Plot saved as profiling_plot.png")
