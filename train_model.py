import pandas as pd
from sklearn.model_selection import train_test_split
from sklearn.ensemble import RandomForestClassifier
from sklearn.metrics import accuracy_score
import joblib

df = pd.read_csv("dataset.csv")   

# Split features 
X = df.drop("PersonClass", axis=1)
y = df["PersonClass"]

# Split data into training and testing sets
X_train, X_test, y_train, y_test = train_test_split(
    X, y, test_size=0.2, random_state=42, shuffle=True
)

model = RandomForestClassifier(
    n_estimators=250,
    max_depth=None,
    random_state=42
)

model.fit(X_train, y_train)

#predictions on the test set
y_pred = model.predict(X_test)

# check accurancy
accuracy = accuracy_score(y_test, y_pred)
print(f"Model accuracy: {accuracy * 100:.2f}%")

joblib.dump(model, "people_model.pkl")
print("Model saved as people_model.pkl")
