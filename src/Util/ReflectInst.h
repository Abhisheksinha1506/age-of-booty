#undef REFLECT_INT
#undef REFLECT_BOOL
#undef REFLECT_FLOAT

// TODO: remove specific ConfigClass reference!
#define REFLECT_INT(Name,Value) { #Name, CLASS_OFFSET(ConfigClass,Name), Int, Value },
#define REFLECT_BOOL(Name,Value) { #Name, CLASS_OFFSET(ConfigClass,Name), Bool, Value },
#define REFLECT_FLOAT(Name,Value) { #Name, CLASS_OFFSET(ConfigClass,Name), Float, Value },
