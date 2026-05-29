package com.njust.csp.mapper;

import com.njust.csp.POJO.StudentInformation;
import org.apache.ibatis.annotations.Mapper;
import org.apache.ibatis.annotations.Param;
import org.springframework.stereotype.Repository;

import java.util.List;

@Mapper
@Repository
public interface StudentMapper { //查询学生信息的接口
    void setPriority(@Param("priority") int priority, @Param("number") String number);
    void addStudent(StudentInformation studentInformation);
    void updateStudentInfo(StudentInformation studentInformation);

    void deleteByNumber(@Param("number") String number);
    StudentInformation getStudentByNumber(@Param("number") String number);
    StudentInformation getStudentByName(@Param("name") String name);
    List<StudentInformation> getStudentOrderByString(@Param("str") String str);
    List<StudentInformation> getStudentByFreeChance(@Param("freeChance") int freeChance);
}
