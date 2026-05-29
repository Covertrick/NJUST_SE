package com.six666.medicaldevicetestingsystem.entity;


import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import org.springframework.boot.autoconfigure.domain.EntityScan;

import java.util.Date;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("projectofficers")
@EntityScan
public class ProjectOfficers {
    int Projectid;
    int Accountid;
    String training;
    String examination;
    Date trainingendtime;
    Date examinationendtime;
    int assessmentvideo;
    String assessmentvideostatus;
    int assessmentpaper;
    String Assessmentpaperstatus;
}
