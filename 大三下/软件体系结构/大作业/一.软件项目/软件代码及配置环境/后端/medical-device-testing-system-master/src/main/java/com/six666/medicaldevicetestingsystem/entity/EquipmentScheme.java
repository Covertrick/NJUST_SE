package com.six666.medicaldevicetestingsystem.entity;

import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("EquipmentScheme")
public class EquipmentScheme {
    int schemeid;
    int equipmentid;
    int picture;
    String schemenumber;
    String source;
    String schemename;
    int schemedetail;
}
