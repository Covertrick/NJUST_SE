package com.six666.medicaldevicetestingsystem.entity;

import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("Equipmentlist")
public class EquipmentList {
    int equipmentid;
    int projectid;
    String equipmentname;
}
