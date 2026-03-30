for file in ../data/input/*.csv; 
do filename=$(basename "$file"); 
../build/DA_Max_Flow -b "$file" "output_${filename}"; 
done