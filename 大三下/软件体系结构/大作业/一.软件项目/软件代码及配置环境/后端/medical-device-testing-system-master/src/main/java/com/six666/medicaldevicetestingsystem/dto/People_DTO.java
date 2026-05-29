package com.six666.medicaldevicetestingsystem.dto;


import lombok.Data;

import java.util.Date;

@Data
public class People_DTO {
    int res;
    int is_ok;
    Date oktime;
    public People_DTO(int res, int is_ok , Date oktime) {
        this.res = res;
        this.is_ok = is_ok;
        this.oktime = oktime;
    }
}
