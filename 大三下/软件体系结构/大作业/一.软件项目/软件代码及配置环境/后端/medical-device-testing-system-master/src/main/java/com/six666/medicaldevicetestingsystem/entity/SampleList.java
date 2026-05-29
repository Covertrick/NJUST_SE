package com.six666.medicaldevicetestingsystem.entity;

import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("Samplelist")
public class SampleList {
    int sampleid;
    int projectid;
    String source;
    String samplenumber;
    String samplename;
    String model;
    String typename;
}
