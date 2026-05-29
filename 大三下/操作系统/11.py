# -*- coding: gbk -*-
import os
from pypdf import PdfWriter, PdfReader
from typing import List

def merge_pdfs(input_paths: List[str], output_path: str):
    """
    合并多个 PDF 文件到一个单独的文件中。

    Args:
        input_paths: 一个包含所有待合并 PDF 文件完整路径的列表。
        output_path: 合并后输出的 PDF 文件的完整路径。
    """
    pdf_writer = PdfWriter()
    processed_files = 0

    print(f"开始合并 PDF 到: {output_path}")

    for path in input_paths:
        if not os.path.exists(path):
            print(f"警告: 文件 '{path}' 不存在，已跳过。")
            continue
        if not path.lower().endswith('.pdf'):
            print(f"警告: 文件 '{path}' 不是 PDF 文件，已跳过。")
            continue

        try:
            print(f"正在处理: {path}")
            with open(path, 'rb') as f_in:
                pdf_reader = PdfReader(f_in)
                # 检查 PDF 是否被加密且无法读取
                if pdf_reader.is_encrypted:
                    try:
                        # 尝试解密（如果知道密码，可以在这里添加 password='...' 参数）
                        # 对于没有密码的加密（例如只读限制），这可能仍然有效
                         pdf_reader.decrypt('') # 尝试用空密码解密
                    except Exception as decrypt_error:
                         print(f"警告: 文件 '{path}' 被加密且无法解密，已跳过。错误: {decrypt_error}")
                         continue # 跳过这个加密且无法处理的文件

                # 添加每一页到写入器
                for page_num in range(len(pdf_reader.pages)):
                    page = pdf_reader.pages[page_num]
                    pdf_writer.add_page(page)
                processed_files += 1
        except Exception as e:
            print(f"处理文件 '{path}' 时出错: {e}。已跳过。")

    if processed_files > 0:
        # 写入合并后的 PDF 文件
        try:
            with open(output_path, 'wb') as f_out:
                pdf_writer.write(f_out)
            print(f"\n成功合并 {processed_files} 个 PDF 文件到: {output_path}")
        except Exception as e:
            print(f"\n写入输出文件 '{output_path}' 时出错: {e}")
    else:
        print("\n没有成功处理任何 PDF 文件，未生成输出文件。")

# --- 使用示例 ---
if __name__ == "__main__":
    # 1. 指定你要合并的 PDF 文件列表 (请使用文件的实际路径)
    #    确保文件路径是正确的，特别是跨文件夹时。
    #    你可以使用绝对路径或相对于脚本位置的相对路径。
    pdf_files_to_merge = [
        '2022A.pdf',
        '操作系统-2021.pdf',
        '操作系统2023.pdf',
        '操作系统(1).pdf'
    ]

    # 2. 指定合并后输出的 PDF 文件名和路径
    output_merged_pdf = '操作系统试卷.pdf'

    # 3. 调用合并函数
    merge_pdfs(pdf_files_to_merge, output_merged_pdf)