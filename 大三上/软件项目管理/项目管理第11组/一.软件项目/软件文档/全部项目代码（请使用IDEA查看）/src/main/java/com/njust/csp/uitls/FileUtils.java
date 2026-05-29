package com.njust.csp.uitls;

import com.njust.csp.POJO.ExamResults;
import com.njust.csp.TO.NewStudent;
import com.njust.csp.TO.Officialinform;
import com.njust.csp.TO.PreExcelStudent;
import org.apache.poi.ss.usermodel.*;
import org.apache.poi.xssf.usermodel.XSSFWorkbook;

import javax.swing.*;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;

public class FileUtils {
    //读取学生信息名单，获取学生对象集合
    public static List<NewStudent> loadNewStudent(Workbook wb) {

        Sheet sheet = null;
        Row row = null;
        if (wb != null) {
            try {
                // 默认只有一页
//                NumberOfSheets=1
                // 指定页
                sheet = wb.getSheetAt(0);
                // 定义一个list存放该页签里的学生对象集合
                ArrayList<NewStudent> students = new ArrayList<>();
                //获取表头名称
                row = sheet.getRow(0);
                ArrayList<String> sheetHead = new ArrayList<>();//保存表头名称
                HashMap<String, Integer> sheetHeadMap = new HashMap<>();//名称对应的单元格下标
                for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                    String cellValue = row.getCell(cellNum).toString();
                    sheetHead.add(cellValue);
                    //如果是想要读取的信息，加入hashmap中
                    if (cellValue.equals("学号") || cellValue.equals("姓名") || cellValue.equals("入学年份")) {
                        sheetHeadMap.put(cellValue, cellNum);
                    }
                }
                if (sheetHeadMap.size()<3) {
                    JOptionPane.showMessageDialog(null, "选中文件表头错误", "error！", JOptionPane.ERROR_MESSAGE);
                    return null;
                }
//                System.err.println(sheetHead);
//                System.err.println(sheetHeadMap.toString());
                // 循环行
                for (int rowNum = 1; rowNum <= sheet.getLastRowNum(); rowNum++) {
                    //创建一个学生对象保存本行所需数据
                    // 指定行的值
                    row = sheet.getRow(rowNum);
                    //如果本行第一个单元格为空，则默认此表已读取完成，退出循环
                    if (row.getCell(0).toString().equals(""))
                        break;
                    // 循环列
                    NewStudent student = new NewStudent();
                    for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                        if (sheetHeadMap.containsValue(cellNum)) {
                            Cell cell = sheet.getRow(rowNum).getCell(cellNum);
                            //将内容都设置成字符串
                            cell.setCellType(CellType.STRING);
                            String value = cell.toString();
                            if (cellNum == sheetHeadMap.get("学号")) {
                                student.setNumber(value);
                            }
                            if (cellNum == sheetHeadMap.get("姓名")) {
                                student.setName(value);
                            }
                            if (cellNum == sheetHeadMap.get("入学年份")) {
                                student.setTimeOfAdmission(value);
                            }
                        }
                    }
                    //学生对象加入学生列表
                    students.add(student);
                }
//                System.err.println(students);
                return students;
            } catch (Exception e) {
                e.printStackTrace();
            }
        }
        return null;
    }

    //读取预报名文件获取学生对象集合
    public static List<PreExcelStudent> loadPreExcel(Workbook wb) {
        Sheet sheet = null;
        Row row = null;

        if (wb != null) {
            try {
                // 指定第一页
                sheet = wb.getSheetAt(0);
                // 定义一个list存放该页签里的学生对象集合
                ArrayList<PreExcelStudent> students = new ArrayList<>();
                //获取表头名称
                row = sheet.getRow(0);
                //通过表头名称判断表格格式，选择相应的读取方式
                //开头是学号，是有两页的类型 读取两页分别为免费和自费即可
                if (row.getCell(0).toString().equals("学号")) {
                    for (int i = 0; i < 2; i++) {
                        sheet = wb.getSheetAt(i);
                        row = sheet.getRow(0);
                        ArrayList<String> sheetHead = new ArrayList<>();//保存表头名称
                        HashMap<String, Integer> sheetHeadMap = new HashMap<>();//名称对应的单元格下标
                        for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                            String cellValue = row.getCell(cellNum).toString();
                            sheetHead.add(cellValue);
                            //如果是想要读取的信息，加入hashmap中
                            if (cellValue.equals("学号") || cellValue.equals("姓名")) {
                                sheetHeadMap.put(cellValue, cellNum);
                            }
                        }
                        // 循环行
                        for (int rowNum = 1; rowNum <= sheet.getLastRowNum(); rowNum++) {
                            //创建一个学生对象保存本行所需数据
                            // 指定行的值
                            row = sheet.getRow(rowNum);
                            //如果本行第一个单元格为空，则默认此表已读取完成，退出循环
                            if (row.getCell(0).toString().equals(""))
                                break;
                            // 循环列
                            PreExcelStudent student = new PreExcelStudent();
                            for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                                if (sheetHeadMap.containsValue(cellNum)) {
                                    Cell cell = sheet.getRow(rowNum).getCell(cellNum);
                                    cell.setCellType(CellType.STRING);
                                    String value = cell.toString();
                                    if (cellNum == sheetHeadMap.get("学号")) {
                                        student.setNumber(value);
                                    }
                                    if (cellNum == sheetHeadMap.get("姓名")) {
                                        student.setName(value);
                                    }
                                    //第一页免费，第二页自费
                                    student.setFree(i == 0);
                                }
                            }
                            //学生对象加入学生列表
                            System.err.println(student);
                            students.add(student);
                        }
                    }
//                    System.err.println(students);
                    return students;
                }
                //第一个是姓名 代表研究生表
                if (row.getCell(0).toString().equals("姓名")) {
                    ArrayList<String> sheetHead = new ArrayList<>();//保存表头名称
                    HashMap<String, Integer> sheetHeadMap = new HashMap<>();//名称对应的单元格下标
                    for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                        String cellValue = row.getCell(cellNum).toString();
                        sheetHead.add(cellValue);
                        //如果是想要读取的信息，加入hashmap中
                        if (cellValue.equals("学号") || cellValue.equals("姓名") || cellValue.equals("免费/自费")) {
                            sheetHeadMap.put(cellValue, cellNum);
                        }
                    }
                    // 循环行
                    for (int rowNum = 1; rowNum <= sheet.getLastRowNum(); rowNum++) {
                        //创建一个学生对象保存本行所需数据
                        // 指定行的值
                        row = sheet.getRow(rowNum);
                        //如果本行第一个单元格为空，则默认此表已读取完成，退出循环
                        if (row.getCell(0).toString().equals(""))
                            break;
                        // 循环列
                        PreExcelStudent student = new PreExcelStudent();
                        for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                            if (sheetHeadMap.containsValue(cellNum)) {
                                Cell cell = sheet.getRow(rowNum).getCell(cellNum);
                                cell.setCellType(CellType.STRING);
                                String value = cell.toString();
                                if (cellNum == sheetHeadMap.get("学号")) {
                                    student.setNumber(value);
                                }
                                if (cellNum == sheetHeadMap.get("姓名")) {
                                    student.setName(value);
                                }
                                if (cellNum == sheetHeadMap.get("免费/自费")) {
                                    student.setFree(value.equals("免费"));
                                }
                            }
                        }
                        //学生对象加入学生列表
                        students.add(student);
                    }
//                System.err.println(students);
                    return students;
                }
                //第一个是序号，看第二个
                if (row.getCell(0).toString().equals("序号")) {
                    //第二个是姓名，是钱学森院的
                    if (row.getCell(1).toString().equals("姓名")) {
                        ArrayList<String> sheetHead = new ArrayList<>();//保存表头名称
                        HashMap<String, Integer> sheetHeadMap = new HashMap<>();//名称对应的单元格下标
                        for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                            String cellValue = row.getCell(cellNum).toString();
                            sheetHead.add(cellValue);
                            //如果是想要读取的信息，加入hashmap中
                            if (cellValue.equals("学号") || cellValue.equals("姓名")) {
                                sheetHeadMap.put(cellValue, cellNum);
                            }
                        }
                        // 循环行
                        for (int rowNum = 1; rowNum <= sheet.getLastRowNum(); rowNum++) {
                            //创建一个学生对象保存本行所需数据
                            // 指定行的值
                            row = sheet.getRow(rowNum);
                            //如果本行第一个单元格为空，则默认此表已读取完成，退出循环
                            if (row.getCell(0).toString().equals(""))
                                break;
                            // 循环列
                            PreExcelStudent student = new PreExcelStudent();
                            for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                                if (sheetHeadMap.containsValue(cellNum)) {
                                    Cell cell = sheet.getRow(rowNum).getCell(cellNum);
                                    cell.setCellType(CellType.STRING);
                                    String value = cell.toString();
                                    if (cellNum == sheetHeadMap.get("学号")) {
                                        student.setNumber(value);
                                    }
                                    if (cellNum == sheetHeadMap.get("姓名")) {
                                        student.setName(value);
                                    }
                                    //钱院自费
                                    student.setFree(false);
                                }
                            }
                            //学生对象加入学生列表
                            students.add(student);
                        }
//                System.err.println(students);
                        return students;
                    }
                    //是2021级的
                    else {
                        ArrayList<String> sheetHead = new ArrayList<>();//保存表头名称
                        HashMap<String, Integer> sheetHeadMap = new HashMap<>();//名称对应的单元格下标
                        for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                            String cellValue = row.getCell(cellNum).toString();
                            sheetHead.add(cellValue);
                            //如果是想要读取的信息，加入hashmap中
                            if (cellValue.equals("1、您的学号") || cellValue.equals("2、您的姓名")||cellValue.equals("6、本次考试缴费方式")) {
                                sheetHeadMap.put(cellValue, cellNum);
                            }
                        }
                        // 循环行
                        for (int rowNum = 1; rowNum <= sheet.getLastRowNum(); rowNum++) {
                            //创建一个学生对象保存本行所需数据
                            // 指定行的值
                            row = sheet.getRow(rowNum);
                            //如果本行第一个单元格为空，则默认此表已读取完成，退出循环
                            if (row.getCell(0).toString().equals(""))
                                break;
                            // 循环列
                            PreExcelStudent student = new PreExcelStudent();
                            for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                                if (sheetHeadMap.containsValue(cellNum)) {
                                    Cell cell = sheet.getRow(rowNum).getCell(cellNum);
                                    String value = cell.toString();
                                    if (cellNum == sheetHeadMap.get("1、您的学号")) {
                                        student.setNumber(value);
                                    }
                                    if (cellNum == sheetHeadMap.get("2、您的姓名")) {
                                        student.setName(value);
                                    }
                                    if (cellNum == sheetHeadMap.get("6、本次考试缴费方式")) {
                                        student.setFree(value.equals("免费"));
                                    }
                                }
                            }
                            //学生对象加入学生列表
                            students.add(student);
                        }
//                System.err.println(students);
                        return students;
                    }
                }
                //第一个是学号（必填） 是2022级
                if (row.getCell(0).toString().equals("学号（必填）")) {
                    ArrayList<String> sheetHead = new ArrayList<>();//保存表头名称
                    HashMap<String, Integer> sheetHeadMap = new HashMap<>();//名称对应的单元格下标
                    for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                        String cellValue = row.getCell(cellNum).toString();
                        sheetHead.add(cellValue);
                        //如果是想要读取的信息，加入hashmap中
                        if (cellValue.equals("学号（必填）") || cellValue.equals("姓名（必填）") || cellValue.equals("参与认证方式（必填）")) {
                            sheetHeadMap.put(cellValue, cellNum);
                        }
                    }
                    // 循环行
                    for (int rowNum = 1; rowNum <= sheet.getLastRowNum(); rowNum++) {
                        //创建一个学生对象保存本行所需数据
                        // 指定行的值
                        row = sheet.getRow(rowNum);
                        //如果本行第一个单元格为空，则默认此表已读取完成，退出循环
                        if (row.getCell(0).toString().equals(""))
                            break;
                        // 循环列
                        PreExcelStudent student = new PreExcelStudent();
                        for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                            if (sheetHeadMap.containsValue(cellNum)) {
                                Cell cell = sheet.getRow(rowNum).getCell(cellNum);
                                cell.setCellType(CellType.STRING);
                                String value = cell.toString();
                                if (cellNum == sheetHeadMap.get("学号（必填）")) {
                                    student.setNumber(value);
                                }
                                if (cellNum == sheetHeadMap.get("姓名（必填）")) {
                                    student.setName(value);
                                }
                                if (cellNum == sheetHeadMap.get("参与认证方式（必填）")) {
                                    student.setFree(value.equals("公费") || value.equals("免费"));
                                }
                            }
                        }
                        //学生对象加入学生列表
                        students.add(student);
                    }
//                System.err.println(students);
                    return students;
                }
                JOptionPane.showMessageDialog(null, "选中文件表头错误", "error！", JOptionPane.ERROR_MESSAGE);
                return null;

            } catch (Exception e) {
                e.printStackTrace();
            }
        }
        return null;
    }

    //读取官网信息文件，返回官网信息集合
    public static List<Officialinform> loadOfficialInform(Workbook wb) {

        Sheet sheet = null;
        Row row = null;
        if (wb != null) {
            try {
                // 默认只有一页
//                NumberOfSheets=1
                // 指定页
                sheet = wb.getSheetAt(0);
                // 定义一个list存放该页签里的学生对象集合
                ArrayList<Officialinform> students = new ArrayList<>();
                //获取表头名称
                row = sheet.getRow(2);
                ArrayList<String> sheetHead = new ArrayList<>();//保存表头名称
                HashMap<String, Integer> sheetHeadMap = new HashMap<>();//名称对应的单元格下标
                for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                    String cellValue = row.getCell(cellNum).toString();
                    sheetHead.add(cellValue);
                    //如果是想要读取的信息，加入hashmap中
                    if (cellValue.equals("考生姓名") || cellValue.equals("学号") || cellValue.equals("报名时间") || cellValue.equals("报名类型")) {
                        sheetHeadMap.put(cellValue, cellNum);
                    }
                }

                if (sheetHeadMap.size() < 4){
                    JOptionPane.showMessageDialog(null, "选中文件表头错误", "error！", JOptionPane.ERROR_MESSAGE);
                    return null;
                }
//                System.err.println(sheetHead);
//                System.err.println(sheetHeadMap.toString());
                // 循环行
                for (int rowNum = 3; rowNum <= sheet.getLastRowNum(); rowNum++) {
                    //创建一个学生对象保存本行所需数据
                    // 指定行的值
                    row = sheet.getRow(rowNum);
                    //如果本行第一个单元格为空，则默认此表已读取完成，退出循环
                    if (row.getCell(0).toString().equals(""))
                        break;
                    // 循环列
                    Officialinform student = new Officialinform();
                    for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                        if (sheetHeadMap.containsValue(cellNum)) {
                            Cell cell = sheet.getRow(rowNum).getCell(cellNum);
                            //将内容都设置成字符串
                            cell.setCellType(CellType.STRING);
                            String value = cell.toString();
                            if (cellNum == sheetHeadMap.get("考生姓名")) {
                                student.setName(value);
                            }
                            if (cellNum == sheetHeadMap.get("学号")) {
                                student.setNumber(value);
                            }
                            if (cellNum == sheetHeadMap.get("报名时间")) {
                                student.setTimeOfAdmission(value);
                            }
                            if (cellNum == sheetHeadMap.get("报名类型")) {
                                student.setFree(value.equals("免费") ? true : false);
                            }
                        }
                    }
                    //学生对象加入学生列表
                    students.add(student);
                }
//                System.err.println(students);
                return students;
            } catch (Exception e) {
                e.printStackTrace();
            }
        }
        return null;
    }

    //读取考试成绩文件，返回考试成绩集合
    public static List<ExamResults> addNewExamResults(Workbook wb, String s) {

        Sheet sheet = null;
        Row row = null;
        if (wb != null) {
            try {
                // 默认只有一页
//                NumberOfSheets=1
                // 指定页
                sheet = wb.getSheetAt(0);
                // 定义一个list存放该页签里的学生对象集合
                ArrayList<ExamResults> students = new ArrayList<>();
                //获取表头名称
                row = sheet.getRow(2);
                ArrayList<String> sheetHead = new ArrayList<>();//保存表头名称
                HashMap<String, Integer> sheetHeadMap = new HashMap<>();//名称对应的单元格下标
                for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                    String cellValue = row.getCell(cellNum).toString();
                    sheetHead.add(cellValue);
                    //如果是想要读取的信息，加入hashmap中
                    if (cellValue.equals("学号") || cellValue.equals("认证总分") || cellValue.equals("认证成绩") || cellValue.equals("本次排名(前%)") || cellValue.equals("累计排名(前%)")) {
                        sheetHeadMap.put(cellValue, cellNum);
                    }
                }
                if(sheetHeadMap.size()<5){
                    JOptionPane.showMessageDialog(null, "选中文件表头错误", "error！", JOptionPane.ERROR_MESSAGE);
                    return null;
                }
//                System.err.println(sheetHead);
//                System.err.println(sheetHeadMap.toString());
                // 循环行
                for (int rowNum = 3; rowNum <= sheet.getLastRowNum(); rowNum++) {
                    //创建一个学生对象保存本行所需数据
                    // 指定行的值
                    row = sheet.getRow(rowNum);
                    //如果本行第一个单元格为空，则默认此表已读取完成，退出循环
                    if (row.getCell(0).toString().equals(""))
                        break;
                    // 循环列
                    ExamResults student = new ExamResults();
                    for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                        if (sheetHeadMap.containsValue(cellNum)) {
                            Cell cell = sheet.getRow(rowNum).getCell(cellNum);
                            //将内容都设置成字符串
                            cell.setCellType(CellType.STRING);
                            String value = cell.toString();
                            //初始化student
                            student.setExaminationDate(s);
                            if (cellNum == sheetHeadMap.get("学号")) {
                                student.setNumber(value);
                            }
                            if (cellNum == sheetHeadMap.get("认证总分")) {
                                student.setTotalCertificationScore(Integer.parseInt(value));
                            }
                            if (cellNum == sheetHeadMap.get("认证成绩")) {
                                student.setThisCertificationScore(Integer.parseInt(value));
                            }
                            if (cellNum == sheetHeadMap.get("本次排名(前%)")) {
                                student.setThisRank(Double.parseDouble(value));
                            }
                            if (cellNum == sheetHeadMap.get("累计排名(前%)")) {
                                student.setCompareRank(Double.parseDouble(value));
                            }


                        }
                    }
                    //学生对象加入学生列表
                    students.add(student);
                }
//                System.err.println(students);
                return students;
            } catch (Exception e) {
                e.printStackTrace();
            }
        }
        return null;
    }

    //读取考试成绩文件，返回大于300分的考试成绩集合
    public static List<ExamResults> PerfectExamResults(Workbook wb, String s) {

        Sheet sheet = null;
        Row row = null;
        if (wb != null) {
            try {
                // 默认只有一页
//                NumberOfSheets=1
                // 指定页
                sheet = wb.getSheetAt(0);
                // 定义一个list存放该页签里的学生对象集合
                ArrayList<ExamResults> students = new ArrayList<>();
                //获取表头名称
                row = sheet.getRow(2);
                ArrayList<String> sheetHead = new ArrayList<>();//保存表头名称
                HashMap<String, Integer> sheetHeadMap = new HashMap<>();//名称对应的单元格下标
                for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                    String cellValue = row.getCell(cellNum).toString();
                    sheetHead.add(cellValue);
                    //如果是想要读取的信息，加入hashmap中
                    if (cellValue.equals("学号") || cellValue.equals("认证总分") || cellValue.equals("认证成绩") || cellValue.equals("本次排名(前%)") || cellValue.equals("累计排名(前%)")) {
                        sheetHeadMap.put(cellValue, cellNum);
                    }
                }
//                System.err.println(sheetHead);
//                System.err.println(sheetHeadMap.toString());
                // 循环行
                for (int rowNum = 3; rowNum <= sheet.getLastRowNum(); rowNum++) {
                    //创建一个学生对象保存本行所需数据
                    // 指定行的值
                    row = sheet.getRow(rowNum);
                    //如果本行第一个单元格为空，则默认此表已读取完成，退出循环
                    if (row.getCell(0).toString().equals(""))
                        break;
                    // 循环列
                    ExamResults student = new ExamResults();
                    for (int cellNum = 0; cellNum < row.getLastCellNum(); cellNum++) {
                        if (sheetHeadMap.containsValue(cellNum)) {
                            Cell cell = sheet.getRow(rowNum).getCell(cellNum);
                            //将内容都设置成字符串
                            cell.setCellType(CellType.STRING);
                            String value = cell.toString();
                            //初始化student
                            student.setExaminationDate(s);
                            if (cellNum == sheetHeadMap.get("学号")) {
                                student.setNumber(value);
                            }
                            if (cellNum == sheetHeadMap.get("认证总分")) {
                                student.setTotalCertificationScore(Integer.parseInt(value));
                            }
                            if (cellNum == sheetHeadMap.get("认证成绩")) {
                                student.setThisCertificationScore(Integer.parseInt(value));
                            }
                            if (cellNum == sheetHeadMap.get("本次排名(前%)")) {
                                student.setThisRank(Double.parseDouble(value));
                            }
                            if (cellNum == sheetHeadMap.get("累计排名(前%)")) {
                                student.setCompareRank(Double.parseDouble(value));
                            }


                        }
                    }
                    //学生对象加入学生列表
                    if(student.getThisCertificationScore()>=300){
                        students.add(student);
                    }

                }
//                System.err.println(students);
                return students;
            } catch (Exception e) {
                e.printStackTrace();
            }
        }
        return null;
    }

    //读取正式报名文件
    public static void loadFormalExcel(Workbook wb) {

    }

    //传入PreExcelStudent集合，导出EXCEL表格
    public static void exportExcel(ArrayList<PreExcelStudent> students, String fileName) {
        try {
            //创建工作簿
            Workbook workbook = new XSSFWorkbook();
            //
            String path = "C:\\CSPEXCEL\\";
            File temp = new File(path);
            //目录不存在则创建一下
            if (!temp.exists()) {
                boolean mkdir = temp.mkdir();
            }

            FileOutputStream file = new FileOutputStream(path + fileName);
            //创建sheet工作簿
            Sheet sheet0 = workbook.createSheet("表1");
            String[] heads = new String[]{"学号", "姓名", "免费", "备注"};
            creatHead(sheet0, heads);
            for (int i = 0; i < students.size(); i++) {
                //创建行
                Row row = sheet0.createRow(i + 1);
                //创建列
                row.createCell(0).setCellValue(students.get(i).getNumber());
                row.createCell(1).setCellValue(students.get(i).getName());
                row.createCell(2).setCellValue(students.get(i).isFree() ? "是" : "否");
                row.createCell(3).setCellValue(students.get(i).getRemark());
            }
//            //创建表头行
//            Row row0 = sheet0.createRow(0);
//            //创建cell单元格并写进内容
//            Cell cell0 = row0.createCell(0);
//            cell0.setCellValue("学号");
//            Cell cell1 = row0.createCell(1);
//            cell1.setCellValue("姓名");
//            Cell cell2 = row0.createCell(2);
//            cell2.setCellValue("免费");
//            Cell cell3 = row0.createCell(3);
//            cell3.setCellValue("备注");

            //写入
            workbook.write(file);
        } catch (IOException e) {
            e.printStackTrace();
        }
    }

    //传入Officialinform集合，导出EXCEL表格
    public static void exportOfficialInformExcel(ArrayList<Officialinform> students, String fileName) {
        try {
            //创建工作簿
            Workbook workbook = new XSSFWorkbook();
            //
            String path = "C:\\CSPEXCEL\\";
            File temp = new File(path);
            //目录不存在则创建一下
            if (!temp.exists()) {
                boolean mkdir = temp.mkdir();
            }

            FileOutputStream file = new FileOutputStream(path + fileName);
            //创建sheet工作簿
            Sheet sheet0 = workbook.createSheet("表1");
            String[] heads = new String[]{"考试姓名", "学号", "报名时间", "报名类型", "备注"};
            creatHead(sheet0, heads);
            for (int i = 0; i < students.size(); i++) {
                //创建行
                Row row = sheet0.createRow(i + 1);
                //创建列
                row.createCell(0).setCellValue(students.get(i).getName());
                row.createCell(1).setCellValue(students.get(i).getNumber());
                row.createCell(2).setCellValue(students.get(i).getTimeOfAdmission());
                row.createCell(3).setCellValue(students.get(i).isFree() ? "免费" : "自费");
                row.createCell(4).setCellValue(students.get(i).getRemark());
            }
//            //创建表头行
//            Row row0 = sheet0.createRow(0);
//            //创建cell单元格并写进内容
//            Cell cell0 = row0.createCell(0);
//            cell0.setCellValue("学号");
//            Cell cell1 = row0.createCell(1);
//            cell1.setCellValue("姓名");
//            Cell cell2 = row0.createCell(2);
//            cell2.setCellValue("免费");
//            Cell cell3 = row0.createCell(3);
//            cell3.setCellValue("备注");

            //写入
            workbook.write(file);
        } catch (IOException e) {
            e.printStackTrace();
        }
    }

    //创建表头行
    public static void creatHead(Sheet sheet, String[] heads) {
        //创建表头行
        Row row0 = sheet.createRow(0);
        for (int i = 0; i < heads.length; i++) {
            row0.createCell(i).setCellValue(heads[i]);
        }
    }
}
