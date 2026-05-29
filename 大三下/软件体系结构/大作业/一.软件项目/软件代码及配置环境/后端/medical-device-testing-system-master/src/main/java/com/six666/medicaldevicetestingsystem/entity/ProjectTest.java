package com.six666.medicaldevicetestingsystem.entity;

import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.Date;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("projecttest")
public class ProjectTest {
    private int testid;
    private int projectid;
    private int epoch;
    private String state;
    private Date testtime;
}
