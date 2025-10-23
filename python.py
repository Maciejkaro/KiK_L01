import sys

def convert_counts_to_probs(input_filename, output_filename):
    """
    Reads a file with n-gram counts, calculates probabilities,
    and saves them to a new file.
    """
    counts = []
    total_count = 0

    print(f"Reading counts from {input_filename}...")
    try:
        with open(input_filename, 'r', encoding='utf-8') as f:
            for line in f:
                parts = line.strip().split()
                if len(parts) == 2:
                    ngram = parts[0]
                    try:
                        count = int(parts[1])
                        counts.append((ngram, count))
                        total_count += count
                    except ValueError:
                        print(f"Warning: Could not parse count in line: {line.strip()}")
                else:
                    print(f"Warning: Skipping malformed line: {line.strip()}")
    except FileNotFoundError:
        print(f"Error: Input file not found: {input_filename}")
        return

    if total_count == 0:
        print("Error: No valid data found or total count is zero.")
        return

    print(f"Total count calculated: {total_count}")
    print(f"Writing probabilities to {output_filename}...")
    
    with open(output_filename, 'w', encoding='utf-8') as f:
        for ngram, count in counts:
            probability = count / total_count
            f.write(f"{ngram} {probability:.10f}\n")
    
    print("Conversion complete.")

if __name__ == "__main__":
    if len(sys.argv) != 3:
        print("Usage: python convert_counts.py <input_file> <output_file>")
        sys.exit(1)
    
    input_file = sys.argv[1]
    output_file = sys.argv[2]
    convert_counts_to_probs(input_file, output_file)