package com.njust.csp.POJO;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@NoArgsConstructor
@AllArgsConstructor
@Data
public class StudentInformation { //数据库内的信息
    String name;
    String number;
    boolean freeChance;
    int priority;
    String timeOfAdmission;
}
