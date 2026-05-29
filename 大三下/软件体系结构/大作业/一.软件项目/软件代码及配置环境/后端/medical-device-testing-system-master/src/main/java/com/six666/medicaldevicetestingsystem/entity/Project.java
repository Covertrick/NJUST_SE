package com.six666.medicaldevicetestingsystem.entity;

import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.Date;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("project")
public class Project {
    private int projectid;
    private String projectname;
    private Date projecttime;
    private String projecttype;
    private String categories;
    private String standardnumber;
}
