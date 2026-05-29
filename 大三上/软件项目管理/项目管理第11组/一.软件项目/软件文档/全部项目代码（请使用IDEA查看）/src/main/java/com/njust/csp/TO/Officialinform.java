package com.njust.csp.TO;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
public class Officialinform {
    String name;
    String number;
    String timeOfAdmission;
    boolean isFree;
    String remark;
}
