package com.six666.medicaldevicetestingsystem.service;

import org.springframework.web.multipart.MultipartFile;

public interface File_Service {
    Boolean save_file(MultipartFile file, String path, String name);
    boolean delete_file(String pathname);
}
