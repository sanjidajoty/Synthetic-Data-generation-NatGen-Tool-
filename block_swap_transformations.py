import copy
import os
import re
import json
from typing import Union, Tuple
import sys
import subprocess
import itertools

from pycparser import CParser,c_ast
from collections import Counter
from typing import Union, Tuple
import logging
import multiprocessing as mp

import numpy as np

logging.basicConfig(level = logging.INFO)
logger = logging.getLogger("Synthetic Data: ")


from tree_sitter import Language, Parser, Node


def append_to_path(path):
    if path not in sys.path:
        sys.path.append(path)

project_path = os.getcwd()

project_path = project_path.split("transformations")[0] + "transformations"
data_dir = project_path + '/data/'
append_to_path(project_path)

language = 'c'
parser_path = project_path.split("NatGen")[0] + 'NatGen/parser/languages.so'
lang_object = Language(parser_path, language)
parser = Parser()
parser.set_language(lang_object)
append_to_path(project_path.split("transformations")[0])

from src.data_preprocessors.language_processors import (
   JavaAndCPPProcessor,
   CSharpProcessor,
   PythonProcessor,
)

# print("Pass")

from src.data_preprocessors.transformations.transformation_base import TransformationBase

processor_function = {
    "java": [JavaAndCPPProcessor.block_swap_java],
    "c": [JavaAndCPPProcessor.block_swap_c],
    "cpp": [JavaAndCPPProcessor.block_swap_c],
}


class BlockSwap(TransformationBase):
    """
    Swapping if_else block
    """
    def __init__(self, parser_path, language):
        super(BlockSwap, self).__init__(parser_path=parser_path, language=language)
        self.language = language
        self.transformations = processor_function[language]
        processor_map = {
            "java": self.get_tokens_with_node_type,
            "c": self.get_tokens_with_node_type,
            "cpp": self.get_tokens_with_node_type,
            "python": PythonProcessor.get_tokens,
        }
        self.final_processor = processor_map[self.language]

    def transform_code(
            self,
            code: Union[str, bytes],
    ) -> Tuple[str, object]:
        success = False
        transform_functions = copy.deepcopy(self.transformations)
        
        while not success and len(transform_functions) > 0:
            function = np.random.choice(transform_functions)
            transform_functions.remove(function)
            modified_code, success = function(code, self)
            if success:
                code = modified_code
        root_node = self.parse_code(
            code=code
        )
        return_values = self.final_processor(
            code=code.encode(),
            root=root_node
        )
        if isinstance(return_values, tuple):
            tokens, types = return_values
        else:
            tokens, types = return_values, None
        # return re.sub("[ \t\n]+", " ", " ".join(tokens)),{"types": types,"success": success}
        return format_c(" ".join(tokens)), {"types": types, "success": success}
  
def format_c(source_code):
    process = subprocess.Popen(['clang-format'], 
                           stdin=subprocess.PIPE, 
                           stdout=subprocess.PIPE, 
                           stderr=subprocess.PIPE, 
                           text=True)
    formatted_code, error = process.communicate(input=source_code)
    return (formatted_code if process.returncode == 0 else source_code)



if __name__ == '__main__':
    
    c_code =[]

    #c_code = read_and_convert_column(sven_sorted.jsonl, func_src_before)
    #jsonl_file_path = 'sven_sorted.jsonl'
    #column_to_read = 'func_src_before'

    c_code1 = """void foo(){
        int time = 20;
        if (time < 15) {
          time=10;
        }
        else if (time == 16)
        {
          time=11;
        }
         else {
          System.out.println("Good evening.");
        }
    }
    """
    c_code.append(c_code1)
    c_code2 = """int search(int[] arr, int key, int low, int high){
        // Unsupported, malformed, or trailing garbage. Release entire stack.
        while(low<=high) {
            int mid = low + ((high - low)/2);
            if(arr[mid] == key) { return mid; }
            else {high =mid+1;} 
        }
        return -1
    }"""
    c_code.append(c_code2)

    c_code3 ="""long WebPImage::getHeaderOffset(byte *data, long data_size,
                                    byte *header, long header_size) {
        long pos = -1;
        /* stop is called even after start failed :-( */
        for (long i=0; i < data_size - header_size; i++) {
            if (memcmp(header, &data[i], header_size) == 0) {
                pos = i;
                break;
            }
        }
        return pos;
    }"""
    c_code.append(c_code3)

    # print(c_code)

    # input_map = {
    #     #"java": ("java", java_code),
    #     "c": ("c", c_code),
    #     #"cpp": ("cpp", c_code),
    # }

    # for codes in c_code: 
    # #lang, code = input_map[lang]
    #     lang = "c"
    #     code = codes
    #     print("Original code is: ", code)
    #     no_transform = BlockSwap(parser_path, lang)
        
    #     # print("language is: ",lang)
    #     #print(no_transform)
    #     code, meta = no_transform.transform_code(code)
    #     if lang == "python":
    #         code = PythonProcessor.beautify_python_code(code.split())
    #     print("After block swapping:", code)
    #     print("\n")
    #     #print("meta is:", meta)
    #     print("=" * 150)

def read_jsonl(data_path):
    f = open(data_path, "r")
    data = [json.loads(ex) for ex in f]
    f.close()
    return data  

    # code_directory = os.path.realpath(os.path.join(os.path.realpath(__file__), '../../../../'))
    # parser_path = os.path.join(code_directory, "parser/languages.so")
    # print("parser path is:",parser_path)
    #php
    #for lang in ["java", "python", "js", "c", "cpp", "go", "ruby", "cs"]:


def write_file(path, data):
    folder = os.path.dirname(path)

    if folder != '' and not os.path.exists(folder):
        os.makedirs(folder)
    if len(data) == 0:
        return
    if isinstance(data, list):
        if isinstance(data[0], dict):
            data = '\n'.join([json.dumps(ex) for ex in data])
        else:
            data = '\n'.join(data)
    f = open(path, 'w', encoding='utf-8')
    f.write(data)
    f.close()




m = "50"
# data = read_jsonl(f"{data_dir}/sven_sorted.jsonl")  
data = read_jsonl(f"{data_dir}/loop_var_oprnd_combine_50.jsonl") 

final_data = []
index = 0

for ex in data:
    lang = "c"
    no_transform = BlockSwap(parser_path, lang)
    index += 1
    exx = copy.deepcopy(ex)
    exx['vul'] = exx['func_src_before']
    # code1, meta = no_transform.transform_code(ex['func_src_before'])
    code1, meta = no_transform.transform_code(ex['augmented'])
    exx['augmented'] = code1
    print(f"{index}. augmented data",exx['augmented'])
    exx['contrast'] = exx['func_src_after']
    # code2, meta = no_transform.transform_code(ex['func_src_after'])
    code2, meta = no_transform.transform_code(ex['augmented_contrast'])
    exx['augmented_contrast'] = code2
    exx['target'] = 1
    exx['index'] = index
    final_data.append(exx)

    dir = "augmented_combined"
    
   

    write_file(f"{data_dir}/{dir}/{dir}_{m}/{index}/vul.c", ex['func_src_before'])
    write_file(f"{data_dir}/{dir}/{dir}_{m}/{index}/aug.c", exx['augmented'])
    write_file(f"{data_dir}/{dir}/{dir}_{m}/{index}/nonvul.c", ex['func_src_after'])
    write_file(f"{data_dir}/{dir}/{dir}_{m}/{index}/nvul_aug.c", exx['augmented_contrast'])

write_file(f"{data_dir}/{dir}_{m}.jsonl", final_data)