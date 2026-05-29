package com.six666.medicaldevicetestingsystem.dto;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
public class Equipment_Scheme_DTO {
    int scheme_id;
    int equipment_id;
    String picture_url;
    String scheme_number;
    String source;
    String scheme_name;
    String scheme_detail;
    int num=0;
}
