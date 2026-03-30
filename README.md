INSTRUCTIONS


For Interactive Menu:

- Load CMake Project
- Select DA_Max_Flow
- Run



For Batch Mode:

- Open terminal
- Enter cmake-build-debug
- Run 'for file in ../data/input/*.csv; do filename=$(basename "$file"); ./DA_Max_Flow -b "$file" "output_${filename}"; done'



To Check Results:

- Run 'bash check.sh'