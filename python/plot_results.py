import pandas as pd
import matplotlib.pyplot as plt
import os

# 1. Read the diverse output
df = pd.read_csv('../cpp/simulation_results.txt')

# 2. Identify all tested data lengths
lengths = df['data_length'].unique()

print(f"Detected message lengths: {lengths}")

for msg_len in lengths:
    # Filter data for this specific message length
    df_len = df[df['data_length'] == msg_len]
    
    # Create a subfolder for this length to keep things organized
    folder_name = f'../cpp/results_len_{msg_len}'
    if not os.path.exists(folder_name):
        os.makedirs(folder_name)

    n_values = df_len['n'].unique()

    for n_val in n_values:
        subset_n = df_len[df_len['n'] == n_val]
        plt.figure(figsize=(18, 6))

        # Graph 1: Success Rate + RS Limit
        plt.subplot(1, 3, 1)
        for k_val in subset_n['k'].unique():
            subset_k = subset_n[subset_n['k'] == k_val]
            line, = plt.plot(subset_k['errors'], subset_k['success_rate'] * 100, 
                             marker='o', linewidth=2, label=f'k={k_val}')
            
            rs_limit = subset_k['standard_rs_limit'].iloc[0]
            plt.axvline(x=rs_limit, color=line.get_color(), linestyle='--', alpha=0.4)

        plt.title(f'Success Rate (n={n_val}, Data Len={msg_len})\nDotted = Standard RS Limit')
        plt.xlabel('Errors per Block')
        plt.ylabel('Success Rate (%)')
        plt.legend()
        plt.grid(True, alpha=0.3)
        plt.ylim(-5, 105)

        # Graph 2: List Size
        plt.subplot(1, 3, 2)
        for k_val in subset_n['k'].unique():
            subset_k = subset_n[subset_n['k'] == k_val]
            plt.plot(subset_k['errors'], subset_k['avg_candidates'], 
                     marker='s', linewidth=2, label=f'k={k_val}')

        plt.title(f'Avg Candidate List Size (n={n_val})')
        plt.xlabel('Errors per Block')
        plt.ylabel('Candidates')
        plt.legend()
        plt.grid(True, alpha=0.3)

        # Graph 3: Decoding Time
        plt.subplot(1, 3, 3)
        for k_val in subset_n['k'].unique():
            subset_k = subset_n[subset_n['k'] == k_val]
            plt.plot(subset_k['errors'], subset_k['avg_decode_time_ms'], 
                     marker='^', linewidth=2, label=f'k={k_val}')

        plt.title(f'Avg Time per Block (n={n_val})')
        plt.xlabel('Errors per Block')
        plt.ylabel('Time (ms)')
        plt.legend()
        plt.grid(True, alpha=0.3)

        # Save into the specific folder
        filename = f'{folder_name}/analysis_n{n_val}.png'
        plt.tight_layout()
        plt.savefig(filename)
        plt.close()

print(f"Done! All graphs are saved in the '../cpp/results_len_X' folders.")