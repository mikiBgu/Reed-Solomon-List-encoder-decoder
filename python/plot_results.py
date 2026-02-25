import pandas as pd
import matplotlib.pyplot as plt

# 1. Read the output from the C++ program
df = pd.read_csv('../cpp/simulation_results.txt')

# 2. Find all the unique codeword lengths (n values)
n_values = df['n'].unique()

print("Generating graphs...")

# 3. Create a separate image for each 'n'
for n_val in n_values:
    # Filter the data for just this 'n'
    subset_n = df[df['n'] == n_val]
    
    plt.figure(figsize=(12, 5))

    # Graph 1: Success Rate vs Errors
    plt.subplot(1, 2, 1)
    # Plot a line for each 'k' value
    for k_val in subset_n['k'].unique():
        subset_k = subset_n[subset_n['k'] == k_val]
        plt.plot(subset_k['errors'], subset_k['success_rate'] * 100, marker='o', linewidth=2, label=f'Block Size (k) = {k_val}')

    plt.title(f'Decoding Success Rate (Codeword Length n={n_val})')
    plt.xlabel('Number of Errors per Block')
    plt.ylabel('Success Rate (%)')
    plt.legend()
    plt.grid(True)
    plt.ylim(-5, 105)

    # Graph 2: List Size vs Errors
    plt.subplot(1, 2, 2)
    # Plot a line for each 'k' value
    for k_val in subset_n['k'].unique():
        subset_k = subset_n[subset_n['k'] == k_val]
        plt.plot(subset_k['errors'], subset_k['avg_candidates'], marker='s', linewidth=2, label=f'Block Size (k) = {k_val}')

    plt.title(f'Average Candidate List Size (n={n_val})')
    plt.xlabel('Number of Errors per Block')
    plt.ylabel('Avg Candidates Found')
    plt.legend()
    plt.grid(True)

    # 4. Save the figure
    filename = f'decoding_graphs_n{n_val}.png'
    plt.tight_layout()
    plt.savefig(filename)
    print(f"Saved: {filename}")

plt.show()