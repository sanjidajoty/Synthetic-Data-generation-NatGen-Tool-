
**•	To run the codes, tree sitter must have the version 0.20.4
**•	In order to recognize the module src, it's required to set the path using export PYTHONPATH="${PYTHONPATH}:/my/other/path"

Inside NatGen folder goto src then data_preprocessors and finally inside transformations folder all the transformation codes are available. We have performed 4 types of transformation in order to get synthetic dataset.

1. for_while_transformation.py
2. block_swap_transformations.py
3. operand_swap_transformations.py
4. var_rename_percentage.py

First, we transform sven dataset(50) using for_while_transformation.py by 50 percentage and 100 parcentage (file_name:aug_loop_50.jsonl and aug_loo0_100.jsonl)

Then, we use these transformed data as a input dataset into block_swap_transformations.py program and again we transform 50% and 100%  
(file_name:loop_block_50.jsonl and loop_block_100.jsonl)

After implementing 2 transformations, we have sent these dataset as a input through operand_swap_transformations.py program and we further transformed 50% and 100% (file name: loop_block_oprnd_50.jsonl and loop_block_oprnd_100.jsonl)

Finally, after implemention of the above 3 transformations, we have send these dataset into var_rename_percentage.py in order to change the variable names by 100% and 50% of total variables which is our final augmented dataset which we have used for model's memorization test. (file name: augmented_combined_v2_50.jsonl and augmented_combined_v2_100.jsonl)
