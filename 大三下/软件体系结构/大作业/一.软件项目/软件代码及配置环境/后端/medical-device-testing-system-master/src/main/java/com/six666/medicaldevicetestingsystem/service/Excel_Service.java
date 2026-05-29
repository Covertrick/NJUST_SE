package com.six666.medicaldevicetestingsystem.service;

import java.io.IOException;
import java.util.List;

public interface Excel_Service {
    List<List<String>> readExcelFile(String filePath) throws IOException;
    <T> void exportListToExcel(List<T> list, String[] headers, String filePath) throws IOException;
}
