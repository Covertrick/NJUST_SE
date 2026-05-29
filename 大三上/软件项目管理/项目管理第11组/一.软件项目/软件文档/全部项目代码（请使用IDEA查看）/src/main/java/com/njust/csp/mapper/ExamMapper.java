package com.njust.csp.mapper;

import com.njust.csp.POJO.ExamResults;
import org.apache.ibatis.annotations.Mapper;
import org.apache.ibatis.annotations.Param;
import org.springframework.stereotype.Repository;

import java.util.List;

@Mapper
@Repository
public interface ExamMapper {
    void addNewExamResult(ExamResults examResults);
    void updateExamResult(ExamResults examResults);
    void deleteByNumberDate(@Param("number") String number,@Param("examination_date") String examination_date);
    List<ExamResults> getExamResultByNumber(@Param("number") String number);
    List<ExamResults> getExamResultOnlyByDate(@Param("examination_date") String examination_date);
    ExamResults getExamResultByDate(@Param("examination_date") String examination_date, @Param("number") String number);
    List<ExamResults> getExamResultByDateOrderByString(@Param("examination_date") String examination_date,@Param("str") String str);//查询某次时间的考试，按成绩等条件输出
    List<ExamResults> getExamResultOrderByString(@Param("str") String str);
}
