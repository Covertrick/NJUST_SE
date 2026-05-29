package com.njust.csp.service;

import com.njust.csp.POJO.ExamResults;
import com.njust.csp.TO.NewStudent;
import com.njust.csp.TO.Officialinform;
import com.njust.csp.TO.PreExcelStudent;
import com.njust.csp.POJO.StudentInformation;
import com.njust.csp.mapper.ExamMapper;
import com.njust.csp.mapper.StudentMapper;
import com.njust.csp.uitls.FileUtils;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Service;

import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;

@Service
public class CspService {
    @Autowired
    StudentMapper studentMapper;
    @Autowired
    ExamMapper examMapper;

    //根据学号查询学生信息
    public StudentInformation getStudentByNumber(String number) {
        return studentMapper.getStudentByNumber(number);
    }

    //根据姓名查询学生信息
    public StudentInformation getStudentByName(String name) {
        return studentMapper.getStudentByName(name);
    }

    //根据学生的某个属性排序
    public List<StudentInformation> getStudentOrderByString(String str) {
        return studentMapper.getStudentOrderByString(str);
    }

    public List<StudentInformation> getStudentByFreeChance(int freeChance) {
        return studentMapper.getStudentByFreeChance(freeChance);
    }

    //根据学号查询考试信息
    public List<ExamResults> getExamResultByNumber(String number) {
        return examMapper.getExamResultByNumber(number);
    }

    //根据考试时间查询考试信息
    public List<ExamResults> getExamResultByDate(String number) {
        return examMapper.getExamResultOnlyByDate(number);
    }

    //根据学号和考试时间查询考试
    public ExamResults getExamResultByNumberAndDate(String number, String date) {
        return examMapper.getExamResultByDate(date, number);
    }

    //查询某次时间的考试，按成绩等条件排序
    public List<ExamResults> getExamResultByDateOrderByString(String date, String str) {
        return examMapper.getExamResultByDateOrderByString(date, str);
    }

    //根据考试的某个属性排序
    public List<ExamResults> getExamResultOrderByString(String str) {
        return examMapper.getExamResultOrderByString(str);
    }

    /**
     * 新增单个学生
     *
     * @param studentInformation 学生信息
     */
    public void addStudent(StudentInformation studentInformation) {
        studentMapper.addStudent(studentInformation);
    }

    /**
     * 新增单个考试记录
     *
     * @param examResults 考试记录
     */
    public void addExamResult(ExamResults examResults) {
        examMapper.addNewExamResult(examResults);
    }

    /**
     * 更新单个学生信息
     *
     * @param studentInformation 学生信息
     */
    public void updateStudent(StudentInformation studentInformation) {
        studentMapper.updateStudentInfo(studentInformation);
    }

    /**
     * 更新考试记录
     *
     * @param examResults 考试记录
     */
    public void updateExamResult(ExamResults examResults) {
        examMapper.updateExamResult(examResults);
    }

    /**
     * 删除学生信息
     *
     * @param studentInformation 学生信息
     */
    public void delStudent(StudentInformation studentInformation) {
        studentMapper.deleteByNumber(studentInformation.getNumber());
    }

    /**
     * 删除考试记录
     *
     * @param examResults 考试记录
     */
    public void delExamResult(ExamResults examResults) {
        examMapper.deleteByNumberDate(examResults.getNumber(), examResults.getExaminationDate());
    }

    //处理预报名信息，与数据库对比，导出自费学生excel表
    public void handlePreExcel(List<PreExcelStudent> studentList) {
        //查询免费学生、自费学生、错误信息学生集合
        ArrayList<PreExcelStudent> freeStudents = new ArrayList<>();//免费
        ArrayList<PreExcelStudent> notFreeStudents = new ArrayList<>();//自费
        ArrayList<PreExcelStudent> errorStudents = new ArrayList<>();//信息错误
//        System.err.println(studentList);
        for (PreExcelStudent student :
                studentList) {

            //从数据库中获取该学生信息
            StudentInformation studentFromDatabase = studentMapper.getStudentByNumber(student.getNumber());
            //如果查不到，就加入信息错误集合
            if (studentFromDatabase == null) {
                student.setRemark("学号不存在");
                errorStudents.add(student);
                continue;
            }
            //设置优先级为1，表示参加预报名
            studentMapper.setPriority(1, student.getNumber());
            //如果学生选择自费则加入自费集合
            if (!student.isFree()) {
                notFreeStudents.add(student);
                continue;
            }
            //若数据库中有免费次数，且学生选择免费，则加入免费集合
            if (studentFromDatabase.isFreeChance()) {
                freeStudents.add(student);
                continue;
            }
            //没有免费次数，加入自费集合，且学生信息填写错误，加入错误集合
            student.setRemark("无免费次数");//标注错误信息
            errorStudents.add(student);//加入错误集合

        }
        PreExcelStudent totalCost = new PreExcelStudent();
        totalCost.setRemark("自费总人数："+notFreeStudents.size()+"单价："+300+"总费用：" + 300 * notFreeStudents.size());
        notFreeStudents.add(totalCost);
        //根据三个集合分别导出EXCEL表格
        String currentTime = new SimpleDateFormat("yyyy-MM-dd HH_mm_ss").format(new Date());
        //文件名 加上时间避免重复
        String freeExcel = "免费学生" + currentTime + ".xlsx";
        String notFreeExcel = "自费学生" + currentTime + ".xlsx";
        String errorExcel = "信息错误" + currentTime + ".xlsx";
        FileUtils.exportExcel(freeStudents, freeExcel);
        FileUtils.exportExcel(notFreeStudents, notFreeExcel);
        FileUtils.exportExcel(errorStudents, errorExcel);
    }

    //处理学生信息，往数据库添加初始数据
    public void addNewStudent(List<NewStudent> studentList) {
        for (NewStudent student :
                studentList) {
            StudentInformation stuInfo = new StudentInformation(student.getName(), student.getNumber(), true, -1, student.getTimeOfAdmission());
            ExamResults examResults = new ExamResults(student.getNumber(), 0, "1970", 0, 0, 0);
            //往两个表中插入数据
            if (studentMapper.getStudentByNumber(student.getNumber()) == null) {
                studentMapper.addStudent(stuInfo);
            } else {
                studentMapper.updateStudentInfo(stuInfo);
            }
            if (examMapper.getExamResultByNumber(student.getNumber()) == null) {
                examMapper.addNewExamResult(examResults);
            } else {
                examMapper.updateExamResult(examResults);
            }
        }
    }

    //处理考试成绩，往数据库添加考试成绩数据
    public void addNewExamResults(List<ExamResults> studentList) {
        for (ExamResults student :
                studentList) {
            ExamResults examResults = new ExamResults(student.getNumber(), student.getTotalCertificationScore(), student.getExaminationDate(), student.getThisRank(), student.getCompareRank(), student.getThisCertificationScore());
            //往考试成绩表中插入数据
            if (examMapper.getExamResultByDate(student.getExaminationDate(), student.getNumber()) == null) {
                examMapper.addNewExamResult(examResults);
            } else {
                examMapper.updateExamResult(examResults);
            }
            //获取该学生的学号，全部变成自费，更新student表
            StudentInformation studentInformation = studentMapper.getStudentByNumber(student.getNumber());
            studentInformation.setFreeChance(false);
            studentMapper.updateStudentInfo(studentInformation);
        }
    }

    //参数：分数大于300分的考试成绩合集
    //操作：更新student表中的免费次数
    public void updatePerfectStudentFree(List<ExamResults> studentList) {
        for (ExamResults student :
                studentList) {
            //获取该学生的学号，全部变成免费，更新student表
            StudentInformation studentInformation = studentMapper.getStudentByNumber(student.getNumber());
            studentInformation.setFreeChance(true);
            studentMapper.updateStudentInfo(studentInformation);
        }
    }

    //处理官网报名信息，导出错误信息和未参加却报名了的学生表
    public void handleOffcialInform(List<Officialinform> studentList) {
        //查询错误信息学生集合
        ArrayList<Officialinform> errorStudents = new ArrayList<>();//信息错误
        ArrayList<Officialinform> notAddmisionStudents = new ArrayList<>();//信息错误
        System.err.println(studentList);
        for (Officialinform student :
                studentList) {

            //从数据库中获取该学生信息
            StudentInformation studentFromDatabase = studentMapper.getStudentByNumber(student.getNumber());
            if (studentFromDatabase == null) {
                continue;
            }

            //设置优先级为1，表示参加预报名
            studentMapper.setPriority(1, student.getNumber());
            //未预报名集合

            if (studentFromDatabase.getPriority() <= 0) {
                student.setRemark("该考生未参加预报名");
                notAddmisionStudents.add(student);
                continue;
            }

            //如果姓名不同，加入错误集合
            if (!studentFromDatabase.getName().equals(student.getName())) {
                student.setRemark("考试姓名错误");
                errorStudents.add(student);
                continue;
            }
            /*
            //如果报名时间不同加入错误集合
            if (!studentFromDatabase.getTimeOfAdmission().equals(student.getTimeOfAdmission())) {
                student.setRemark("考试时间错误");
                errorStudents.add(student);
                continue;
            }
            //如果报名类型错误，加入错误集合
            if (studentFromDatabase.isFreeChance() ^ student.isFree()) {
                student.setRemark("报名类型错误");
                errorStudents.add(student);
                continue;
            }
            */
        }
        //根据两个个集合分别导出EXCEL表格
        String currentTime = new SimpleDateFormat("yyyy-MM-dd HH_mm_ss").format(new Date());
        //文件名 加上时间避免重复
        String errorExcel = "官网信息错误" + currentTime + ".xlsx";
        String notAddmisionExcel = "未预报名学生" + currentTime + ".xlsx";

        FileUtils.exportOfficialInformExcel(errorStudents, errorExcel);
        FileUtils.exportOfficialInformExcel(notAddmisionStudents, notAddmisionExcel);
    }


}
