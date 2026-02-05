import matplotlib.pyplot as plt
import numpy as np

dims = ['512 x 512', '1024 x 1024', '2048 x 2048', '4096 x 4096']
untiled = np.array([0.12, 1.2, 23.5, 2172])
tiled = np.array([0.013, 0.12, 1.3, 13])

speedup = untiled / tiled

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(14, 6))

colors = ['#4e79a7' for _ in range(len(dims))]
bars = ax1.bar(dims, speedup, color='#76b7b2', width=0.5)

for bar in bars:
    height = bar.get_height()
    ax1.text(bar.get_x() + bar.get_width()/2., height + 0.5,
             f'{height:.1f}x', ha='center', va='bottom', fontsize=12, fontweight='bold')

ax1.set_ylabel('Speedup Factor (Higher is Better)', fontsize=12)
ax1.set_title('Performance Speedup (Untiled / Tiled)', fontsize=14, fontweight='bold')
ax1.set_ylim(0, 22)
ax1.axhline(y=1, color='gray', linestyle='--', linewidth=0.8, label='Baseline (1x)')
ax1.spines['top'].set_visible(False)
ax1.spines['right'].set_visible(False)

x = np.arange(len(dims))
width = 0.35

rects1 = ax2.bar(x - width/2, untiled, width, label='Untiled', color='#8dd3c7')
rects2 = ax2.bar(x + width/2, tiled, width, label='Tiled', color='#1f404e')

ax2.set_ylabel('Time (s) - Log Scale', fontsize=12)
ax2.set_title('Execution Time (Log Scale)', fontsize=14, fontweight='bold')
ax2.set_xticks(x)
ax2.set_xticklabels(dims)
ax2.legend()
ax2.set_yscale('log')
ax2.set_ylim(0.005, 50) 
ax2.spines['top'].set_visible(False)
ax2.spines['right'].set_visible(False)
ax2.grid(axis='y', which='major', linestyle='-', alpha=0.3)

def autolabel(rects):
    for rect in rects:
        height = rect.get_height()
        ax2.annotate(f'{height}',
                    xy=(rect.get_x() + rect.get_width() / 2, height),
                    xytext=(0, 3),
                    textcoords="offset points",
                    ha='center', va='bottom', fontsize=10)

autolabel(rects1)
autolabel(rects2)

# plt.tight_layout(pad=3.0)
plt.savefig('speedup_analysis.png')