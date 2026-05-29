package com.six666.medicaldevicetestingsystem.dto;

import java.util.Date;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
@Data
@AllArgsConstructor
@NoArgsConstructor
public class Peopleexcel_DTO {
    String name;                                     //Useraccount
    String projecttype;                              //project
    String projectname;                              //project
    String projecttype2;                             //project
    String standardnumber;                           //project
    Date trainingendtime;                            //projectofficer
    String trainingaddress;                          //projectofficer
    Date examinationendtime;                         //projectofficer
    String exminationfileaddress;                    //projectofficer
    String examinationaddress;                       //projectofficer

}
